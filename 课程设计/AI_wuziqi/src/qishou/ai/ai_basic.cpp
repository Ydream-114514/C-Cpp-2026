#include "common.h"
#include "ai_basic.h"
#include "player_factory.h"
namespace{
PlayerRegistrar<AI_basic,AI_basicConfig> reg_ai_search;
const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};

// ================= 估值 =================
// 一条线（已按某一方视角编码：0 空、1 己方、2 对方/边界）上的棋型计数。
struct ShapeCount{
    int five=0; // 已有五连
    int four=0; // 5 格窗口内 4 子 1 空：一个成五点
    int liveThree=0; // 6 格窗口内能一子成活四的棋型（直活三/跳活三）
    int three=0; // 5 格窗口内 3 子 2 空：可发展成四的三
    int two=0; // 5 格窗口内 2 子 3 空
    int one=0; // 5 格窗口内 1 子 4 空
};
// 棋型权重：威胁等级从高到低严格递减；成五点（four）是立即威胁，
// 活三（liveThree）下一手能成活四，其余只作为位置分。
const Score_type kWeightFive=Win_score;
const Score_type kWeightFour=1e7;
const Score_type kWeightLiveThree=1e5;
const Score_type kWeightThree=1e3;
const Score_type kWeightTwo=10;
const Score_type kWeightOne=1;
// 对方位置分的权重：1 表示对称估值；想让 AI 更激进可调小。
const Score_type kOppWeight=0.8;
// 估值直接判定的“已确定胜负”不用 Win_score 本体，
// 以便搜索中真正的五连（Win_score-dep）始终优先于估值判定的必胜。
const Score_type kEvalWin=Win_score/2;

Score_type shapeValue(const ShapeCount &s){
    return s.five*kWeightFive+s.four*kWeightFour+s.liveThree*kWeightLiveThree+s.three*kWeightThree+
        s.two*kWeightTwo+s.one*kWeightOne;
}

// 统计整个棋盘上 color 一方的棋型。
ShapeCount countShapes(const Board &mp,int color){
    ShapeCount out;
    auto[R,C]=mp.get_size();
    // 本项目棋盘远小于 64x64。
    std::array<int,64> line{};
    std::array<unsigned char,64*64> win; // 成五点去重标记
    for(int i=0;i<R*C;++i)
        win[i]=0;

    auto process=[&](int r,int c,int dr,int dc,int len){
        if(len<5)
            return;
        for(int i=0;i<len;++i){
            int v=mp.at(r+i*dr,c+i*dc);
            line[i]=(v==Chess_status::Empty)?0:(v==color?1:2);
        }
        // ---- 5 格窗口：滑动统计己方子数与阻挡数 ----
        int own=0,block=0;
        for(int i=0;i<len;++i){
            if(line[i]==1)
                ++own;
            else if(line[i]==2)
                ++block;
            if(i>=5){
                if(line[i-5]==1)
                    --own;
                else if(line[i-5]==2)
                    --block;
            }
            if(i>=4&&block==0){
                if(own==5)
                    ++out.five;
                else if(own==4){
                    // 该窗口唯一的空点即一个成五点；按坐标去重
                    int s=i-4;
                    for(int k=0;k<5;++k)
                        if(line[s+k]==0){
                            int rr=r+(s+k)*dr,cc=c+(s+k)*dc;
                            win[rr*C+cc]=1;
                            break;
                        }
                }else if(own==3)
                    ++out.three;
                else if(own==2)
                    ++out.two;
                else if(own==1)
                    ++out.one;
            }
        }
        // ---- 6 格窗口：活三（两端为空，中间 4 格为 3 己方 + 1 空） ----
        for(int s=0;s+6<=len;++s){
            if(line[s]!=0||line[s+5]!=0)
                continue;
            int midOwn=0,midEmpty=0;
            for(int k=1;k<=4;++k){
                int x=line[s+k];
                if(x==1)
                    ++midOwn;
                else if(x==0)
                    ++midEmpty;
                else{
                    midOwn=-1;
                    break;
                }
            }
            if(midOwn==3&&midEmpty==1)
                ++out.liveThree;
        }
    };
    for(int r=0;r<R;++r)
        process(r,0,0,1,C); // 横
    for(int c=0;c<C;++c)
        process(0,c,1,0,R); // 竖
    for(int c=0;c<C;++c)
        process(0,c,1,1,std::min(R,C-c)); // 右下
    for(int r=1;r<R;++r)
        process(r,0,1,1,std::min(R-r,C));
    for(int c=0;c<C;++c)
        process(0,c,1,-1,std::min(R,c+1)); // 左下
    for(int r=1;r<R;++r)
        process(r,C-1,1,-1,std::min(R-r,C));

    for(int i=0;i<R*C;++i)
        out.four+=win[i]?1:0;
    return out;
}
} // namespace

Action AI_basic::turn(const Board &board)const{
    if(!thinking_){
        thinking_=1;
        auto self=shared_from_this();
        future_=async(launch::async,[self,board](){return self->computeMove(board);});
        DEBUG_LOG("AI starts thinking...");
        return {ACT_JUMP,-1,-1};
    }else if(future_.wait_for(0ms)==future_status::ready){
        auto result=future_.get();
        thinking_=0;
        return result;
    }else return {ACT_JUMP,-1,-1};
}

Score_type AI_basic::calc(const Board &mp,int color)const{
    return shapeValue(countShapes(mp,color));
}
Score_type AI_basic::get_score(const Board &mp,int sideToMove)const{
    ShapeCount mine=countShapes(mp,color);
    ShapeCount theirs=countShapes(mp,3-color);
    if(mine.five>0)
        return Win_score;
    if(theirs.five>0)
        return-Win_score;

    // 以下直接判定胜负，减少只靠搜索层数才能发现的战术；
    // 判定结果用 kEvalWin（< Win_score），保证真正成五的着法优先。
    bool myTurn=(sideToMove==color);
    const ShapeCount &cur=myTurn?mine:theirs; // 当前走子方
    const ShapeCount &other=myTurn?theirs:mine;
    Score_type sign=myTurn?1:-1;
    if(cur.four>0)
        return sign*kEvalWin; // 当前走子方有成五点
    if(other.four>=2)
        return-sign*kEvalWin; // 对方活四/双四：挡不住
    if(other.four==0&&cur.liveThree>0)
        return sign*kEvalWin; // 一手成活四，胜

    return shapeValue(mine)-shapeValue(theirs)*kOppWeight;
}
vector<pair<int,int>> AI_basic::open_four_points(const Board &mp,int who)const{
    vector<pair<int,int>> pts;
    auto[R,C]=mp.get_size();
    auto add=[&](int r,int c){
        if(!mp.in(r,c)||mp.at(r,c)!=Chess_status::Empty)
            return;
        for(auto &p:pts)
            if(p.first==r&&p.second==c)
                return;
        pts.emplace_back(r,c);
    };
    for(const auto &[dr,dc]:dirs){
        for(int r=0;r<R;++r)
            for(int c=0;c<C;++c){
                int er=r+5*dr,ec=c+5*dc;
                if(!mp.in(er,ec))
                    continue;
                // 6 格窗口两端必须为空
                if(mp.at(r,c)!=Chess_status::Empty||mp.at(er,ec)!=Chess_status::Empty)
                    continue;
                int own=0,empty=0,mr=-1,mc=-1;
                bool blocked=false;
                for(int k=1;k<=4;++k){
                    int nr=r+k*dr,nc=c+k*dc;
                    int v=mp.at(nr,nc);
                    if(v==who)
                        ++own;
                    else if(v==Chess_status::Empty){
                        ++empty;
                        mr=nr;
                        mc=nc;
                    }else{
                        blocked=true;
                        break;
                    }
                }
                if(!blocked&&own==3&&empty==1)
                    add(mr,mc);
            }
    }
    return pts;
}

bool AI_basic::check(const Board &mp,int x,int y)const{
    if(mp.at(x,y)!=Chess_status::Empty)
        return 0;
    for(int k=-pace;k<=pace;++k)
        for(int l=-pace;l<=pace;++l)
            if(mp.in(x+k,y+l)&&mp.at(x+k,y+l)!=Chess_status::Empty)
                return 1;
    return 0;
}

template<typename T=vector<int>> struct model{
    vector<int> model;
    vector<pair<int,T>> pos;
};

bool AI_basic::check_model(
    const Board &mp,int r,int c,int dr,int dc,const vector<int> &_model,int color,bool rev)const{
    int len=_model.size();
    if(mp.in(r,c)&&mp.in(r+(len-1)*dr,c+(len-1)*dc)){
        if(rev){
            for(int i=0;i<len;++i)
                if(mp.at(r+i*dr,c+i*dc)!=_model[len-i-1]*color)
                    return 0;
            return 1;
        }else{
            for(int i=0;i<len;++i)
                if(mp.at(r+i*dr,c+i*dc)!=_model[i]*color)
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
            if(!mp.in(nr,nc)||mp.at(nr,nc)!=color)
                break;
            ++cnt;
        }
        for(int s=1;s<5;++s){
            int nr=r-dr*s,nc=c-dc*s;
            if(!mp.in(nr,nc)||mp.at(nr,nc)!=color)
                break;
            ++cnt;
        }
        if(cnt>=5)
            return true;
    }
    return false;
}
Action AI_basic::check_Four(const Board &mp,int color)const{
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp.at(r,c)==Chess_status::Empty&&check(mp,r,c)&&completeFive(mp,r,c,color))
                return{ACT_MOVE,r,c};
    return{ACT_JUMP,-1,-1};
}
Action AI_basic::check_Four_at(const Board &mp,int r,int c,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int off=0;off<5;++off){
            int sr=r-off*dr,sc=c-off*dc;
            for(auto &it:One_step_kill_model)
                if(check_model(mp,sr,sc,dr,dc,it.model,color,0)){
                    int cnt=it.pos[0].first;
                    return{ACT_MOVE,sr+dr*cnt,sc+dc*cnt};
                }
        }
    return{ACT_JUMP,-1,-1};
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
    if(res.type!=ACT_JUMP)
        return res;
    if(dep==0)
        return{ACT_JUMP,-1,-1};
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            for(auto &[dr,dc]:dirs)
                for(auto &it:vcf_model)
                    if(check_model(mp,r,c,dr,dc,it.model,color,0))
                        for(auto &[d1,pos1]:it.pos)
                            for(auto &d2:pos1){
                                int mr=r+dr*d1,mc=c+dc*d1;
                                int yr=r+dr*d2,yc=c+dc*d2;
                                mp.place(mr,mc,color);
                                mp.place(yr,yc,3-color);
                                res=check_Four(mp,3-color);
                                if(res.type!=ACT_JUMP){
                                    mp.unplace(mr,mc);
                                    mp.unplace(yr,yc);
                                    continue;
                                }
                                res=vcf(mp,dep-1,color);
                                mp.unplace(mr,mc);
                                mp.unplace(yr,yc);
                                if(res.type!=ACT_JUMP)
                                    return{ACT_MOVE,mr,mc};
                            }
    return{ACT_JUMP,-1,-1};
}

Action AI_basic::vct(Board &mp,int dep,int color,unsigned long long Hash)const{
    auto st=chrono::steady_clock::now();
    vct_deadline=st+chrono::milliseconds(vctTimeLimitMs_);
    Action res={ACT_JUMP,-1,-1};
    for(int i=1;i<=dep;++i){
        res=vct_impl(mp,i,color,Hash);
        auto ed=chrono::steady_clock::now();
        DEBUG_LOG("dep=%d,time=%lldms",i,std::chrono::duration_cast<std::chrono::milliseconds>(ed-st).count());
        if(ed>vct_deadline)
            break;
    }
    return{ACT_JUMP,-1,-1};
}

Action AI_basic::vct_impl(Board &mp,int dep,int color,unsigned long long Hash)const{
    if(chrono::steady_clock::now()>vct_deadline)
        return{ACT_JUMP,-1,-1};

    if(const auto cached=zobristhash.find(Hash);cached!=zobristhash.end()){
        auto[r,c]=cached->second;
        if(mp.in(r,c)&&mp.at(r,c)==Chess_status::Empty)
            return{ACT_MOVE,r,c};
        zobristhash.erase(cached);
    }

    vector<pair<int,int>> cand;
    cand.reserve(row*col);
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp.at(r,c)==Chess_status::Empty&&check(mp,r,c))
                cand.emplace_back(r,c);

    // 返回 who 当前所有能直接成五的点（落子即五连）
    auto five_points=[&](int who){
        vector<pair<int,int>> pts;
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c)
                if(mp.at(r,c)==Chess_status::Empty&&check(mp,r,c)&&completeFive(mp,r,c,who))
                    pts.emplace_back(r,c);
        return pts;
    };

    // 收集 (pr,pc) 这一手形成的所有活三的对手拦截点
    auto three_blocks=[&](int pr,int pc,int who){
        vector<pair<int,int>> blocks;
        auto add=[&](int r,int c){
            if(!mp.in(r,c)||mp.at(r,c)!=Chess_status::Empty)
                return;
            for(auto &p:blocks)
                if(p.first==r&&p.second==c)
                    return;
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

    // 前提：mp.at(pr,pc)==color，且这一手形成活三（不构成冲四）。
    // 对手的应手有两种：拦截该活三，或选择自己冲四。
    // 所有应手之后己方仍能赢，这一手冲三才算成立。
    auto three_wins=[&](int pr,int pc)->bool {
        auto blocks=three_blocks(pr,pc,color);
        if(blocks.empty())
            return false;
        unsigned long long baseHash=Add(Hash,pr,pc,color);

        // 对手拦截
        for(auto &[br,bc]:blocks){
            mp.place(br,bc,3-color);
            auto res=vct_impl(mp,dep-1,color,Add(baseHash,br,bc,3-color));
            mp.unplace(br,bc);
            if(res.type==ACT_JUMP)
                return false;
        }

        // 对手选择冲四
        for(auto &[qr,qc]:cand){
            if(mp.at(qr,qc)!=Chess_status::Empty)
                continue;
            bool is_block=false;
            for(auto &[br,bc]:blocks)
                if(br==qr&&bc==qc){
                    is_block=true;
                    break;
                }
            if(is_block)
                continue;
            mp.place(qr,qc,3-color);
            auto counter=check_Four_at(mp,qr,qc,3-color);
            if(counter.type!=ACT_JUMP){
                auto res=vct_impl(mp,dep-1,color,Add(baseHash,qr,qc,3-color));
                mp.unplace(qr,qc);
                if(res.type==ACT_JUMP)
                    return false;
            }else{
                mp.unplace(qr,qc);
            }
        }
        return true;
    };

    // 0. 己方立即成五
    {
        auto my_five=five_points(color);
        if(!my_five.empty()){
            auto[r,c]=my_five[0];
            zobristhash[Hash]={r,c};
            return{ACT_MOVE,r,c};
        }
    }
    if(dep<=0)
        return{ACT_JUMP,-1,-1};

    // 对手有立即成五的威胁：己方必须先挡住。
    // 若对手有两个不同的成五点，一手无法全部挡住。
    auto opp_five=five_points(3-color);
    if(opp_five.size()>=2)
        return{ACT_JUMP,-1,-1};
    if(opp_five.size()==1){
        int br=opp_five[0].first,bc=opp_five[0].second;
        mp.place(br,bc,color);
        bool win=false;
        auto four=check_Four_at(mp,br,bc,color);
        if(four.type!=ACT_JUMP){
            // 拦截的同时形成冲四：对手必须再挡
            auto[ignore,mr,mc]=four;
            mp.place(mr,mc,3-color);
            auto res=
                vct_impl(mp,dep-1,color,Add(Add(Hash,br,bc,color),mr,mc,3-color));
            mp.unplace(mr,mc);
            if(res.type!=ACT_JUMP)
                win=true;
        }else{
            // 拦截的同时形成活三：对手可以拦截或反冲四
            win=three_wins(br,bc);
        }
        mp.unplace(br,bc);
        if(win){
            zobristhash[Hash]={br,bc};
            return{ACT_MOVE,br,bc};
        }
        return{ACT_JUMP,-1,-1};
    }

    // 1. 先尝试冲四：落子形成冲四后，对手必须挡，然后递归
    for(auto &[r,c]:cand){
        if(mp.at(r,c)!=Chess_status::Empty)
            continue;
        mp.place(r,c,color);
        auto four=check_Four_at(mp,r,c,color);
        if(four.type!=ACT_JUMP){
            auto[ignore,mr,mc]=four;
            mp.place(mr,mc,3-color);
            auto res=
                vct_impl(mp,dep-1,color,Add(Add(Hash,r,c,color),mr,mc,3-color));
            mp.unplace(mr,mc);
            if(res.type!=ACT_JUMP){
                mp.unplace(r,c);
                zobristhash[Hash]={r,c};
                return{ACT_MOVE,r,c};
            }
        }
        mp.unplace(r,c);
    }

    // 2. 再尝试冲三：对手可以拦截，也可以选择自己冲四，全部应手后递归验证
    for(auto &[r,c]:cand){
        if(mp.at(r,c)!=Chess_status::Empty)
            continue;
        mp.place(r,c,color);
        // 同时形成冲四的走法已在上面的冲四循环中验证过，这里跳过：
        // 否则会漏掉“对手先挡冲四”这一应手而误判。
        bool win=check_Four_at(mp,r,c,color).type==ACT_JUMP&&three_wins(r,c);
        mp.unplace(r,c);
        if(win){
            zobristhash[Hash]={r,c};
            return{ACT_MOVE,r,c};
        }
    }
    return{ACT_JUMP,-1,-1};
}
Action AI_basic::suansha(Board &mp)const{
    DEBUG_LOG("%s","start my check_Four");
    auto res=check_Four(mp,color);
    if(res.type!=ACT_JUMP)
        return res;
    DEBUG_LOG("%s","not find my check_Four");

    DEBUG_LOG("%s","start duishou check_Four");
    res=check_Four(mp,3-color);
    if(res.type!=ACT_JUMP)
        return res;
    DEBUG_LOG("%s","not find duishou check_Four");

    DEBUG_LOG("%s","start my vct");
    res=vct(mp,vctDepth_,color,computeHash(mp));
    if(res.type!=ACT_JUMP)
        return res;
    zobristhash.clear();
    DEBUG_LOG("%s","not find my vct");

    DEBUG_LOG("%s","start my vcf");
    res=vcf(mp,vcfDepth_,color);
    if(res.type!=ACT_JUMP)
        return res;
    DEBUG_LOG("%s","not find my vcf");

    return{ACT_JUMP,-1,-1};
}
Action AI_basic::Rand_step(const Board &board)const{
    vector<pair<int,int>> c;
    for(int i=0;i<row;++i)
        for(int j=0;j<col;++j)
            if(check(board,i,j))
                c.emplace_back(i,j);
    if(c.empty())
        return{ACT_JUMP,-1,-1};
    auto[x,y]=c[randInt(0,(int)c.size()-1)];
    return{ACT_MOVE,x,y};
}
Action AI_basic::computeMove(Board mp)const{
    int cnt=mp.count();
    if(cnt==0)
        return{ACT_MOVE,row/2,col/2};
    else if(cnt==1){
        vector<Action> st;
        for(int dr=-1;dr<=1;++dr)
            for(int dc=-1;dc<=1;++dc){
                int r=row/2+dr,c=col/2+dc;
                if(mp.in(r,c)&&mp.at(r,c)==Chess_status::Empty)
                    st.push_back({ACT_MOVE,r,c});
            }
        if(st.empty()||rand_float(0.2))
            return Rand_step(mp);
        else
            return st[randInt(0,st.size()-1)];
    }else{
        DEBUG_LOG("%s","start suansha");
        auto res=suansha(mp);
        if(res.type!=ACT_JUMP)
            return res;
        DEBUG_LOG("%s","not find suansha");
        return Rand_step(mp);
    }
}
