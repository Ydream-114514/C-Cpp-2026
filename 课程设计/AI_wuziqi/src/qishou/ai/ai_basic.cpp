#include "common.h"
#include "ai_basic.h"
#include "player_factory.h"
namespace{
    PlayerRegistrar<AI_basic,AI_basicConfig> reg_ai_search;
    const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
    
    Score_type Calc(int cnt,int pc1,int pc2){
        if(cnt>=5) return Win_score;
        else if(cnt==4&&(pc1+pc2)) return Win_score;
        else if(cnt==3&&pc1&&pc2&&(pc1+pc2>=3)) return 1e12;
        return exp(pow(cnt/3.0f,(cnt>=3?1:0.1)*3*atan(pc1*pc2)));
    }
}

Action AI_basic::turn(const Board &board)const{
    if(!thinking_){
        thinking_=1;
        auto self=shared_from_this();
        future_=async(launch::async,[self,board](){
            return self->computeMove(board);
        });
        return {ACT_JUMP,-1,-1};
    }
    if(future_.wait_for(0ms)==future_status::ready){
        auto result=future_.get();
        thinking_=0;
        return result;
    }
    return {ACT_JUMP,-1,-1};
}

Score_type AI_basic::scan(const Board &mp,int r,int c,int dr,int dc,int color)const{
    Score_type score=0;
    int pr=r,pc=c;
    int run=0;       // 当前连续己方子数
    int left=0;      // 该连续段左侧的连续空位数
    int empties=0;   // 当前连续空位数
    while(mp.in(pr,pc)){
        int v=mp[pr][pc];
        if(v==color){
            if(run>0&&empties==0) ++run;
            else{
                if(run>0) score+=Calc(run,left,empties);
                run=1;
                left=empties;
            }
            empties=0;
        }else if(v==Chess_status::Empty){
            ++empties;
        }else{       // 对方棋子或边界：结束当前连续段
            if(run>0){
                score+=Calc(run,left,empties);
                run=0;
            }
            empties=0;
        }
        pr+=dr,pc+=dc;
    }
    if(run>0) score+=Calc(run,left,empties);
    return score;
}
Score_type AI_basic::calc(const Board & mp,int color)const{
    Score_type score=0;
    for(int r=0;r<row;++r)
        score+=scan(mp,r,0,0,1,color);
    for(int c=0;c<col;++c)
        score+=scan(mp,0,c,1,0,color);
    for(int r=0;r<row;++r){
        score+=scan(mp,r,0,1,1,color);
        score+=scan(mp,r,col-1,1,-1,color);
    }
    for(int c=1;c<col-1;++c){
        score+=scan(mp,0,c,1,1,color);
        score+=scan(mp,0,c,1,-1,color);
    }
    return score;
}
Score_type AI_basic::get_score(const Board &mp)const{
    auto score1=calc(mp,color);
    auto score2=calc(mp,3-color);
    if(score1>=Win_score) return Win_score;
    if(score2>=Win_score) return -Win_score;
    return score1-score2*0.6f;
}

bool AI_basic::check(const Board &mp,int x,int y)const{
    if(mp[x][y]!=Chess_status::Empty) return 0;
    for(int k=-pace;k<=pace;++k)
        for(int l=-pace;l<=pace;++l)
            if(mp.in(x+k,y+l)&&mp[x+k][y+l]!=Chess_status::Empty)
                return 1;
    return 0;
}

template<typename T=vector<int>>
struct model{
    vector<int> model;
    vector<pair<int,T>> pos;
};

bool AI_basic::check_model(const Board  &mp,int r,int c,int dr,int dc,const vector<int> &_model,int color,bool rev)const{
    int len=_model.size();
    if(mp.in(r,c)&&mp.in(r+(len-1)*dr,c+(len-1)*dc)){
        if(rev){
            for(int i=0;i<len;++i)
                if(mp[r+i*dr][c+i*dc]!=_model[len-i-1]*color)
                    return 0;
            return 1;
        }else{
            for(int i=0;i<len;++i)
                if(mp[r+i*dr][c+i*dc]!=_model[i]*color)
                    return 0;
            return 1;
        }
    }
    return 0;
}
model<> One_step_kill_model[]={
    {{0,1,1,1,1},{{0,{}}}},
    {{1,0,1,1,1},{{1,{}}}},
    {{1,1,0,1,1},{{2,{}}}},
    {{1,1,1,0,1},{{3,{}}}},
    {{1,1,1,1,0},{{4,{}}}},
};
bool AI_basic::completeFive(const Board &mp,int r,int c,int color)const{
    for(const auto &[dr,dc]:dirs){
        int cnt=1;
        for(int s=1;s<5;++s){
            int nr=r+dr*s,nc=c+dc*s;
            if(!mp.in(nr,nc)||mp[nr][nc]!=color) break;
            ++cnt;
        }
        for(int s=1;s<5;++s){
            int nr=r-dr*s,nc=c-dc*s;
            if(!mp.in(nr,nc)||mp[nr][nc]!=color) break;
            ++cnt;
        }
        if(cnt>=5) return true;
    }
    return false;
}
Action AI_basic::check_Four(const Board &mp,int color)const{
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&check(mp,r,c)
               &&completeFive(mp,r,c,color))
                return {ACT_MOVE,r,c};
    return {ACT_JUMP,-1,-1};
}
Action AI_basic::check_Four_at(const Board &mp,int r,int c,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int off=0;off<5;++off){
            int sr=r-off*dr,sc=c-off*dc;
            for(auto &it:One_step_kill_model)
                if(check_model(mp,sr,sc,dr,dc,it.model,color,0)){
                    int cnt=it.pos[0].first;
                    return {ACT_MOVE,sr+dr*cnt,sc+dc*cnt};
                }
        }
    return {ACT_JUMP,-1,-1};
}
const vector<int> live3_pattern={0,0,1,1,1,0,0};
model<> live3_block_models[]={
    {{0,0,1,1,1,0},{{0,{}},{1,{}},{5,{}}}},
    {{0,1,1,0,1,0},{{0,{}},{3,{}},{5,{}}}},
    {{0,1,1,1,0,0},{{0,{}},{4,{}},{5,{}}}},
    {{0,1,0,1,1,0},{{0,{}},{2,{}},{5,{}}}},
};
model<> vcf_model[]={
    {{0,0,1,1,1},{{0,{1}},{1,{0}}}},
    {{0,1,0,1,1},{{0,{2}},{2,{0}}}},
    {{0,1,1,0,1},{{0,{3}},{3,{0}}}},
    {{1,0,0,1,1},{{1,{2}},{2,{1}}}},
    {{1,0,1,0,1},{{1,{3}},{3,{1}}}},
    {{1,1,0,0,1},{{2,{3}},{3,{2}}}},
    {{1,0,1,1,0},{{1,{4}},{4,{1}}}},
    {{1,1,0,1,0},{{2,{4}},{4,{2}}}},
    {{1,1,1,0,0},{{3,{4}},{4,{3}}}},
};
Action AI_basic::vcf(Board &mp,int dep,int color)const{
    auto res=check_Four(mp,color);
    if(res.type!=ACT_JUMP) return res;
    if(dep==0) return {ACT_JUMP,-1,-1};
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            for(auto &[dr,dc]:dirs)
                for(auto &it:vcf_model)
                    if(check_model(mp,r,c,dr,dc,it.model,color,0))
                    for(auto &[d1,pos1]:it.pos)
                        for(auto &d2:pos1){
                            int mr=r+dr*d1,mc=c+dc*d1;
                            int yr=r+dr*d2,yc=c+dc*d2;
                            mp[mr][mc]=color;
                            mp[yr][yc]=3-color;
                            res=check_Four(mp,3-color);
                            if(res.type!=ACT_JUMP){
                                mp[mr][mc]=mp[yr][yc]=Chess_status::Empty;
                                continue;
                            }
                            res=vcf(mp,dep-1,color);
                            mp[mr][mc]=mp[yr][yc]=Chess_status::Empty;
                            if(res.type!=ACT_JUMP) return {ACT_MOVE,mr,mc};
                        }
    return {ACT_JUMP,-1,-1};
}

Action AI_basic::vct(Board &mp,int dep,int color,unsigned long long Hash)const{
    vct_deadline=chrono::steady_clock::now()+chrono::milliseconds(vctTimeLimitMs_);
    for(int i=1;i<=dep;++i){
        auto res=vct_impl(mp,i,color,Hash);
        if(res.type!=ACT_JUMP) return res;
        if(chrono::steady_clock::now()>vct_deadline)
            return {ACT_JUMP,-1,-1};
    }
    return {ACT_JUMP,-1,-1};
}

Action AI_basic::vct_impl(Board &mp,int dep,int color,unsigned long long Hash)const{
    if(chrono::steady_clock::now()>vct_deadline)
        return {ACT_JUMP,-1,-1};

    if(const auto *cached=zobristhash.find_ptr(Hash)){
        auto [r,c]=*cached;
        if(mp.in(r,c)&&mp[r][c]==Chess_status::Empty)
            return {ACT_MOVE,r,c};
        zobristhash.Erase(Hash);
    }

    vector<pair<int,int>> cand;
    cand.reserve(row*col);
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&check(mp,r,c))
                cand.emplace_back(r,c);

    // 返回 who 当前所有能直接成五的点（落子即五连）
    auto five_points=[&](int who){
        vector<pair<int,int>> pts;
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c)
                if(mp[r][c]==Chess_status::Empty&&check(mp,r,c)
                   &&completeFive(mp,r,c,who))
                    pts.emplace_back(r,c);
        return pts;
    };

    // 收集 (pr,pc) 这一手形成的所有活三的对手拦截点
    auto three_blocks=[&](int pr,int pc,int who){
        vector<pair<int,int>> blocks;
        auto add=[&](int r,int c){
            if(!mp.in(r,c)||mp[r][c]!=Chess_status::Empty) return;
            for(auto &p:blocks)
                if(p.first==r&&p.second==c) return;
            blocks.emplace_back(r,c);
        };
        for(const auto &[dr,dc]:dirs){
            for(int off=0;off<7;++off){
                int sr=pr-off*dr,sc=pc-off*dc;
                if(check_model(mp,sr,sc,dr,dc,live3_pattern,who,0)){
                    add(sr+dr*1,sc+dc*1);
                    add(sr+dr*5,sc+dc*5);
                }
            }
            for(auto &it:live3_block_models){
                int len=it.model.size();
                for(int off=0;off<len;++off){
                    int sr=pr-off*dr,sc=pc-off*dc;
                    if(check_model(mp,sr,sc,dr,dc,it.model,who,0))
                        for(auto &[d,ignore]:it.pos)
                            add(sr+dr*d,sc+dc*d);
                }
            }
        }
        return blocks;
    };

    // 前提：mp[pr][pc]==color，且这一手形成活三（不构成冲四）。
    // 对手的应手有两种：拦截该活三，或选择自己冲四。
    // 所有应手之后己方仍能赢，这一手冲三才算成立。
    auto three_wins=[&](int pr,int pc)->bool {
        auto blocks=three_blocks(pr,pc,color);
        if(blocks.empty()) return false;
        unsigned long long baseHash=zobristhash.Add(Hash,pr,pc,color);

        // 对手拦截
        for(auto &[br,bc]:blocks){
            mp[br][bc]=3-color;
            auto res=vct_impl(mp,dep-1,color,zobristhash.Add(baseHash,br,bc,3-color));
            mp[br][bc]=Chess_status::Empty;
            if(res.type==ACT_JUMP) return false;
        }

        // 对手选择冲四
        for(auto &[qr,qc]:cand){
            if(mp[qr][qc]!=Chess_status::Empty) continue;
            bool is_block=false;
            for(auto &[br,bc]:blocks)
                if(br==qr&&bc==qc){is_block=true;break;}
            if(is_block) continue;
            mp[qr][qc]=3-color;
            auto counter=check_Four_at(mp,qr,qc,3-color);
            if(counter.type!=ACT_JUMP){
                auto res=vct_impl(mp,dep-1,color,zobristhash.Add(baseHash,qr,qc,3-color));
                mp[qr][qc]=Chess_status::Empty;
                if(res.type==ACT_JUMP) return false;
            }else{
                mp[qr][qc]=Chess_status::Empty;
            }
        }
        return true;
    };

    // 0. 己方立即成五
    {
        auto my_five=five_points(color);
        if(!my_five.empty()){
            auto [r,c]=my_five[0];
            zobristhash.Insert(Hash,{r,c});
            return {ACT_MOVE,r,c};
        }
    }
    if(dep<=0) return {ACT_JUMP,-1,-1};

    // 对手有立即成五的威胁：己方必须先挡住。
    // 若对手有两个不同的成五点，一手无法全部挡住。
    auto opp_five=five_points(3-color);
    if(opp_five.size()>=2) return {ACT_JUMP,-1,-1};
    if(opp_five.size()==1){
        int br=opp_five[0].first,bc=opp_five[0].second;
        mp[br][bc]=color;
        bool win=false;
        auto four=check_Four_at(mp,br,bc,color);
        if(four.type!=ACT_JUMP){
            // 拦截的同时形成冲四：对手必须再挡
            auto [ignore,mr,mc]=four;
            mp[mr][mc]=3-color;
            auto res=vct_impl(mp,dep-1,color,
                zobristhash.Add(zobristhash.Add(Hash,br,bc,color),mr,mc,3-color));
            mp[mr][mc]=Chess_status::Empty;
            if(res.type!=ACT_JUMP) win=true;
        }else{
            // 拦截的同时形成活三：对手可以拦截或反冲四
            win=three_wins(br,bc);
        }
        mp[br][bc]=Chess_status::Empty;
        if(win){
            zobristhash.Insert(Hash,{br,bc});
            return {ACT_MOVE,br,bc};
        }
        return {ACT_JUMP,-1,-1};
    }

    // 1. 先尝试冲四：落子形成冲四后，对手必须挡，然后递归
    for(auto &[r,c]:cand){
        if(mp[r][c]!=Chess_status::Empty) continue;
        mp[r][c]=color;
        auto four=check_Four_at(mp,r,c,color);
        if(four.type!=ACT_JUMP){
            auto [ignore,mr,mc]=four;
            mp[mr][mc]=3-color;
            auto res=vct_impl(mp,dep-1,color,
                zobristhash.Add(zobristhash.Add(Hash,r,c,color),mr,mc,3-color));
            mp[mr][mc]=Chess_status::Empty;
            if(res.type!=ACT_JUMP){
                mp[r][c]=Chess_status::Empty;
                zobristhash.Insert(Hash,{r,c});
                return {ACT_MOVE,r,c};
            }
        }
        mp[r][c]=Chess_status::Empty;
    }

    // 2. 再尝试冲三：对手可以拦截，也可以选择自己冲四，全部应手后递归验证
    for(auto &[r,c]:cand){
        if(mp[r][c]!=Chess_status::Empty) continue;
        mp[r][c]=color;
        // 同时形成冲四的走法已在上面的冲四循环中验证过，这里跳过：
        // 否则会漏掉“对手先挡冲四”这一应手而误判。
        bool win=check_Four_at(mp,r,c,color).type==ACT_JUMP
                 &&three_wins(r,c);
        mp[r][c]=Chess_status::Empty;
        if(win){
            zobristhash.Insert(Hash,{r,c});
            return {ACT_MOVE,r,c};
        }
    }
    return {ACT_JUMP,-1,-1};
}
Action AI_basic::suansha(Board &mp)const{
    cerr<<"start my check_Four"<<endl;
    auto res=check_Four(mp,color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find my check_Four"<<endl;

    cerr<<"start duishou check_Four"<<endl;
    res=check_Four(mp,3-color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find duishou check_Four"<<endl;

    cerr<<"start my vct"<<endl;
    res=vct(mp,vctDepth_,color,zobristhash.computeHash(mp));
    if(res.type!=ACT_JUMP) return res;
    zobristhash.clear();
    cerr<<"not find my vct"<<endl;

    cerr<<"start my vcf"<<endl;
    res=vcf(mp,vcfDepth_,color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find my vcf"<<endl;

    return {ACT_JUMP,-1,-1};
}
Action AI_basic::Rand_step(const Board &board)const{
    vector<pair<int,int>> c;
    for(int i=0;i<row;++i)
        for(int j=0;j<col;++j)
            if(check(board,i,j))
                c.emplace_back(i,j);
    auto [x,y]=c[randInt(0,c.size()-1)];
    return{ACT_MOVE,x,y};
}
Action AI_basic::computeMove(Board mp)const{
    int cnt=mp.count();
    if(cnt==0) return {ACT_MOVE,row/2,col/2};
    else if(cnt==1){
        vector<Action> st;
        for(int dr=-1;dr<=1;++dr)
            for(int dc=-1;dc<=1;++dc){
                int r=row/2+dr,c=col/2+dc;
                if(mp.in(r,c)&&mp[r][c]==Chess_status::Empty)
                    st.push_back({ACT_MOVE,r,c});
            }
        if(st.empty()||rand_float(0.2)) return Rand_step(mp);
        else return st[randInt(0,st.size()-1)];
    }else{
        cerr<<"start suansha"<<endl;
        auto res=suansha(mp);
        if(res.type!=ACT_JUMP) return res;
        cerr<<"not find suansha"<<endl;
        return Rand_step(mp);
    }
}
