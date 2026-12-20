#include "ai_MCTS.h"
#include "player_factory.h"

static PlayerRegistrar<AI_MCTS,AI_MCTSConfig> reg_ai_MCTS;

bool check(const Board &mp,int x,int y){
    if(mp[x][y]!=Chess_status::Empty)
        return 0;
    for(int k=-2;k<=2;++k)
        for(int l=-2;l<=2;++l)
            if(mp.in(x+k,y+l)&&mp[x+k][y+l]!=Chess_status::Empty)
                return 1;
    return 0;
}
struct Node{
    Node *fa=nullptr;
    int vis=0,r,c;
    bool isexpand=0;
    int tot=0;
    double val=0;
    double C=1.0,U=0;
    vector<unique_ptr<Node>> son;
    Node(){};
    Node(Node *fa,int r,int c):fa(fa),r(r),c(c){}
    void expansion(const Board &mp){
        son.clear();
        int i=0;
        for(const auto &row:mp){
            for(int j=0;j<(int)row.size();++j)
                if(check(mp,i,j))
                    son.emplace_back(make_unique<Node>(this,i,j));
            ++i;
        }
        tot=(int)son.size();
    }
    Node *get_son(){
        if(son.empty())
            return nullptr;
        for(auto &it:son)
            if(it->vis==0)
                return it.get();
        double logn=log((double)max(1,vis));
        for(auto &it:son)
            it->U=-1.0*it->val/it->vis+C*sqrt(logn/it->vis);
        return max_element(son.begin(),son.end(),[](const unique_ptr<Node> &a,const unique_ptr<Node> &b){
            return a->U<b->U;
        })->get();
    }
};
int existingWinner(const Board &mp){
    int r=0;
    for(const auto &row:mp){
        for(int c=0;c<(int)row.size();++c)
            if(row[c]!=Chess_status::Empty&&mp.check_win(r,c,row[c]))
                return row[c];
        ++r;
    }
    return 0;
}
pair<int,int> findWinningMove(Board &mp,int who,int R,int C){
    for(int r=0;r<R;++r)
        for(int c=0;c<C;++c){
            if(mp[r][c]!=Chess_status::Empty||!check(mp,r,c))
                continue;
            mp[r][c]=who;
            bool win=mp.check_win(r,c,who);
            mp[r][c]=Chess_status::Empty;
            if(win)
                return{r,c};
        }
    return{-1,-1};
}

AI_MCTS::AI_MCTS(AI_MCTSConfig *x)
    :AI_basic(x),model(x->row,x->col),model_weight(max(0.0f,min(1.0f,x->model_weight))){
    has_model=model.load_model(x->model_file);
    if(!has_model)
        cerr<<"[MCTS] 胜率模型加载失败，回退为纯随机模拟: "<<x->model_file<<endl;
}

double AI_MCTS::LeafValue(Board &mp,int color)const{
    int winner=existingWinner(mp);
    if(winner)
        return winner==color?1.0:-1.0;

    // 位置/战术启发式：用 AI_basic 的棋型估值给叶节点一个稳定的局面分，
    // 避免开局阶段（没有胜负和强制战术时）只能靠随机模拟+弱模型而乱下。
    double heur=0.0;
    {
        Score_type s=get_score(mp,color); // get_score 以 AI（this->color）视角
        if(color!=this->color)
            s=-s; // 转成当前 color 视角
        double mag=log1p(fabs(s))/log1p(1e4);
        if(mag>1.0)
            mag=1.0;
        heur=(s>=0?1.0:-1.0)*mag;
    }

    // 先预测，再用模拟继续走子（Simulation 会修改棋盘）
    float winrate=has_model?model.predict(mp,color):0.5f;
    int sim=Simulation(mp,color);
    // 随机模拟在 50 步内大概率分不出胜负（返回 0），此时用启发式代替
    double sim_value=(sim!=0)?(double)sim:heur;
    if(!has_model)
        return sim_value;

    double net_value=2.0*winrate-1.0;
    return model_weight*net_value+(1.0-model_weight)*sim_value;
}

int AI_MCTS::Simulation(Board &mp,int color,int max_dep)const{
    int winner=existingWinner(mp);
    if(winner)
        return winner==color?1:-1;
    auto[R,C]=mp.get_size();
    vector<char> inCan(R*C,0);
    vector<pair<int,int>> can;
    set<pair<int,int>> dust;
    can.reserve(R*C);
    for(int r=0;r<R;++r)
        for(int c=0;c<C;++c)
            if(check(mp,r,c)){
                can.emplace_back(r,c);
                inCan[r*C+c]=1;
            }
    int side=color;
    for(int dep=0;dep<max_dep;++dep){
        if(can.empty())
            return 0;
        int idx=randInt(0,(int)can.size()-1);
        auto[x,y]=can[idx];
        can[idx]=can.back();
        can.pop_back();
        mp[x][y]=side;
        for(int dr=-2;dr<=2;++dr)
            for(int dc=-2;dc<=2;++dc){
                int nr=x+dr,nc=y+dc;
                if(mp.in(nr,nc)&&mp[nr][nc]==Chess_status::Empty&&!inCan[nr*C+nc]){
                    inCan[nr*C+nc]=1;
                    can.emplace_back(nr,nc);
                }
            }
        if(mp.check_win(x,y,side))
            return side==color?1:-1;
        side=3-side;
    }
    return 0;
}
pair<int,int> AI_MCTS::MCTS(Board &mp)const{
    auto root=make_unique<Node>(nullptr,-1,-1);
    root->isexpand=true;
    root->expansion(mp);
    if(root->son.empty())
        return{-1,-1};

    // 根节点按启发式估值裁剪候选：只保留最有希望的若干着法。
    // 否则 MCTS 会在大量近似等价的落点间把访问量摊平，开局表现为
    // 棋子零散、缺乏成片计划。同分时优先靠近棋盘中心。
    {
        struct RootCand{
            Score_type score;
            int idx,r,c;
        };
        vector<RootCand> cands;
        cands.reserve(root->son.size());
        int mr=row/2,mc=col/2;
        for(int i=0;i<(int)root->son.size();++i){
            int r=root->son[i]->r,c=root->son[i]->c;
            mp[r][c]=color;
            Score_type s=get_score(mp,3-color);
            mp[r][c]=Chess_status::Empty;
            cands.push_back({s,i,r,c});
        }
        auto cmp=[mr,mc](const RootCand &a,const RootCand &b){
            if(a.score!=b.score)
                return a.score>b.score;
            int da=abs(a.r-mr)+abs(a.c-mc);
            int db=abs(b.r-mr)+abs(b.c-mc);
            if(da!=db)
                return da<db;
            if(a.r!=b.r)
                return a.r<b.r;
            return a.c<b.c;
        };
        sort(cands.begin(),cands.end(),cmp);
        static const int kRootWidth=8;
        if((int)cands.size()>kRootWidth)
            cands.resize(kRootWidth);
        vector<unique_ptr<Node>> kept;
        kept.reserve(cands.size());
        for(auto &cd:cands)
            kept.push_back(move(root->son[cd.idx]));
        root->son=move(kept);
        root->tot=(int)root->son.size();
    }

    auto start=chrono::steady_clock::now();
    for(int i=0;;++i){
        if((i&63)==0&&chrono::steady_clock::now()-start>chrono::milliseconds(time_limit))
            break;
        Board tmp=mp;
        int cr=color;
        auto rt=root.get();
        vector<Node *> path{rt};
        while(rt->isexpand&&!rt->son.empty()){
            rt=rt->get_son();
            tmp[rt->r][rt->c]=cr;
            cr=3-cr;
            path.emplace_back(rt);
        }
        if(!rt->isexpand){
            rt->isexpand=true;
            bool terminal=tmp.check_win(rt->r,rt->c,3-cr);
            if(!terminal)
                rt->expansion(tmp);
        }
        double val=LeafValue(tmp,cr);
        for(auto it=path.rbegin();it!=path.rend();++it){
            (*it)->vis++;
            (*it)->val+=val;
            val=-val;
        }
    }
    auto res=max_element(root->son.begin(),root->son.end(),[](const unique_ptr<Node> &a,const unique_ptr<Node> &b){
        return a->vis<b->vis;
    })->get();
    return{res->r,res->c};
}
Action AI_MCTS::computeMove(Board mp)const{
    auto res=suansha(mp);
    if(res.type!=ACT_JUMP)
        return res;
    auto[R,C]=mp.get_size();
    if(mp.count()==0)
        return{ACT_MOVE,R/2,C/2};
    auto win=findWinningMove(mp,color,R,C);
    if(win.first!=-1)
        return{ACT_MOVE,win.first,win.second};
    auto block=findWinningMove(mp,3-color,R,C);
    if(block.first!=-1)
        return{ACT_MOVE,block.first,block.second};

    // 活三处理：己方能一手成活四就直接成四（必胜）；
    // 否则对方能一手成活四时，必须挡住其成四点（活三威慑点）。
    auto myLive=open_four_points(mp,color);
    if(!myLive.empty())
        return{ACT_MOVE,myLive[0].first,myLive[0].second};
    auto oppLive=open_four_points(mp,3-color);
    if(!oppLive.empty()){
        // 多个拦截点时，选拦截后局面最有利的一个
        int bx=oppLive[0].first,by=oppLive[0].second;
        Score_type best=-1e300;
        for(auto[r,c]:oppLive){
            mp[r][c]=color;
            Score_type v=get_score(mp,3-color);
            mp[r][c]=Chess_status::Empty;
            if(v>best){
                best=v;
                bx=r;
                by=c;
            }
        }
        return{ACT_MOVE,bx,by};
    }
    auto[r,c]=MCTS(mp);
    if(mp.in(r,c)&&mp[r][c]==Chess_status::Empty)
        return{ACT_MOVE,r,c};
    for(int i=0;i<R;++i)
        for(int j=0;j<C;++j)
            if(mp[i][j]==Chess_status::Empty)
                return{ACT_MOVE,i,j};
    return{ACT_JUMP,-1,-1};
}
