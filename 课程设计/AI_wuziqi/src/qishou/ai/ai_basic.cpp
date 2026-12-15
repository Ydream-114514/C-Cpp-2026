#include "common.h"
#include "ai_basic.h"
#include "player_factory.h"
namespace{
    PlayerRegistrar<AI_basic,AI_basicConfig> reg_ai_search;
    const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
    
    const int kVctTimeLimitMs=2000;
    Score_type Calc(int cnt,int pc1,int pc2){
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
    static stack<pair<int,int>> st;
    auto clean_st=[&](){
        int pcnt=0;
        while(!st.empty()){
            auto [lst,cnt]=st.top();
            st.pop();
            if(lst==1){
                if(st.empty()){
                    score+=Calc(cnt,pcnt,0);
                }else{
                    auto [llst,lcnt]=st.top();
                    st.pop();
                    score+=Calc(cnt,pcnt,lcnt);
                    pcnt=cnt;
                }
            }else pcnt=cnt;
        }
    };
    int cnt=0,lst=-1;
    while(mp.in(pr,pc)){
        if(mp[pr][pc]==lst){
            ++cnt;
        }else{
            if(lst!=-1) st.push({lst,cnt});
            if(mp[pr][pc]!=3-color){
                lst=mp[pr][pc]==color;
                cnt=1;
            }else{
                clean_st();
            }
        }
        pr+=dr,pc+=dc;
    }
    clean_st();
    return score;
}
Score_type AI_basic::calc(const Board & mp,int color)const{
    Score_type score=0;
    for(int r=0;r<row;++r)
        scan(mp,r,0,0,1,color);
    for(int c=0;c<col;++c)
        scan(mp,0,c,1,0,color);
    for(int r=0;r<row;++r){
        scan(mp,r,0,1,1,color);
        scan(mp,r,col-1,1,-1,color);
    }
    for(int c=1;c<col-1;++c){
        scan(mp,0,c,1,1,color);
        scan(mp,0,c,1,-1,color);
    }
    return score;
}
Score_type AI_basic::get_score(const Board &mp)const{
    auto score1=calc(mp,color);
    auto score2=calc(mp,3-color);
    if(score1>=Win_score) return Win_score;
    if(score2>=Win_score) return -Win_score;
    return score1-score2*1.2f;
}

bool AI_basic::check(const Board &mp,int x,int y)const{
    if(mp[x][y]!=Chess_status::Empty) return 0;
    for(int k=-pace;k<=pace;++k)
        for(int l=-pace;l<=pace;++l)
            if(mp.in(x+k,y+l)&&mp[x+k][y+l]!=Chess_status::Empty)
                return 1;
    return 0;
}

struct model{
    vector<int> model;
    vector<pair<int,vector<int>>> pos;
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
model One_step_kill_model[]={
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
Action AI_basic::check_Four_cand(const Board &mp,int color,const vector<pair<int,int>> &cand)const{
    for(auto [r,c]:cand){
        if(mp[r][c]!=Chess_status::Empty) continue;
        if(completeFive(mp,r,c,color)) return {ACT_MOVE,r,c};
    }
    return {ACT_JUMP,-1,-1};
}
Action AI_basic::check_Four(const Board &mp,int color)const{
    vector<pair<int,int>> cand;
    cand.reserve(row*col);
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&check(mp,r,c))
                cand.emplace_back(r,c);
    return check_Four_cand(mp,color,cand);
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
bool AI_basic::check_if_Four_at(const Board &mp,int r,int c,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int off=0;off<5;++off){
            int sr=r-off*dr,sc=c-off*dc;
            for(auto &it:One_step_kill_model)
                if(check_model(mp,sr,sc,dr,dc,it.model,color,0)){
                    return 1;
                }
        }
    return 0;
}
vector<tuple<int,int,Score_type>> AI_basic::select(const Board &mp,const vector<pair<int,int>> &points)const{
    vector<tuple<int,int,Score_type>> st;
    Board mp1(mp.get_size());
    for(auto &[r,c]:points)
        mp1[r][c]=1;
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&check_if_Four_at(mp,r,c,color))
                mp1[r][c]=1;
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp1[r][c]==1){
                mp1[r][c]=color;
                st.emplace_back(r,c,get_score(mp1));
                mp1[r][c]=Chess_status::Empty;
            }
    return st;
}
Action AI_basic::compare(Board &mp,vector<pair<int,int>> points)const{
    auto &&st=select(mp,points);
    static const auto cmp=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)<get<2>(b);
    };
    auto [r,c,s]=*max_element(st.begin(),st.end(),cmp);
    return {ACT_MOVE,r,c};
}
Action AI_basic::_compare(Board &mp,vector<pair<int,int>> points)const{
    auto &&st=select(mp,points);
    static const auto cmp=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)<get<2>(b);
    };
    auto [r,c,s]=*max_element(st.begin(),st.end(),cmp);
    return {ACT_MOVE,r,c};
}
model Two_steps_kill_model[]={
    {{0,0,1,1,1,0},{{1,{}}}},
    {{0,1,1,0,1,0},{{3,{}}}},
    {{0,1,1,1,0,0},{{4,{}}}},
    {{0,1,0,1,1,0},{{2,{}}}},
};

Action AI_basic::check_live_Three(Board &mp,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c){
                if(check_model(mp,r,c,dr,dc,live3_pattern,color,0)){
                    int mr=r+dr*1,mc=c+dc*1;
                    int yr=r+dr*5,yc=c+dc*5;
                    return compare(mp,{{mr,mc},{yr,yc}});
                }
            }
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c)
                for(auto &it:Two_steps_kill_model){
                    if(check_model(mp,r,c,dr,dc,it.model,color,0)){
                        int cnt=it.pos[0].first;
                        return {ACT_MOVE,r+dr*cnt,c+dc*cnt};
                    }
                }
    return {ACT_JUMP,-1,-1};
}
model Two_steps_kill_model1[]={
    {{0,0,1,1,1,0},{{0,{}},{1,{}},{5,{}}}},
    {{0,1,1,0,1,0},{{0,{}},{3,{}},{5,{}}}},
    {{0,1,1,1,0,0},{{0,{}},{4,{}},{5,{}}}},
    {{0,1,0,1,1,0},{{0,{}},{2,{}},{5,{}}}},
};
const vector<int> live3_pattern={0,0,1,1,1,0,0};
Action AI_basic::_check_live_Three(Board &mp,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c){
                if(check_model(mp,r,c,dr,dc,live3_pattern,color,0)){
                    int mr=r+dr*1,mc=c+dc*1;
                    int yr=r+dr*5,yc=c+dc*5;
                    return _compare(mp,{{mr,mc},{yr,yc}});
                }
            }
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c)
                for(auto &it:Two_steps_kill_model){
                    if(check_model(mp,r,c,dr,dc,it.model,color,0)){
                        int cnt=it.pos[0].first;
                        return {ACT_MOVE,r+dr*cnt,c+dc*cnt};
                    }
                }
    return {ACT_JUMP,-1,-1};
}
vector<Action> AI_basic::check_live_Three1(Board &mp,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c){
                if(check_model(mp,r,c,dr,dc,live3_pattern,color,0)){
                    int mr=r+dr*1,mc=c+dc*1;
                    int yr=r+dr*5,yc=c+dc*5;
                    vector<Action> res;
                    res.emplace_back(ACT_MOVE,mr,mc);
                    res.emplace_back(ACT_MOVE,yr,yc);
                    return res;
                }
            }
    for(const auto &[dr,dc]:dirs)
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c)
                for(auto &it:Two_steps_kill_model1){
                    if(check_model(mp,r,c,dr,dc,it.model,color,0)){
                        vector<Action> res;
                        for(auto &[cnt,ignore]:it.pos)
                            res.emplace_back(ACT_MOVE,r+dr*cnt,c+dc*cnt);
                        return res;
                    }
                }
    return {};
}
vector<Action> AI_basic::check_live_Three1_at(const Board &mp,int r,int c,int color)const{
    for(const auto &[dr,dc]:dirs)
        for(int off=0;off<7;++off){
            int sr=r-off*dr,sc=c-off*dc;
            if(check_model(mp,sr,sc,dr,dc,live3_pattern,color,0)){
                int mr=sr+dr*1,mc=sc+dc*1;
                int yr=sr+dr*5,yc=sc+dc*5;
                vector<Action> res;
                res.emplace_back(ACT_MOVE,mr,mc);
                res.emplace_back(ACT_MOVE,yr,yc);
                return res;
            }
        }
    for(const auto &[dr,dc]:dirs)
        for(int off=0;off<6;++off){
            int sr=r-off*dr,sc=c-off*dc;
            for(auto &it:Two_steps_kill_model1) 
                if(check_model(mp,sr,sc,dr,dc,it.model,color,0)){
                    vector<Action> res;
                    for(auto &[cnt,ignore]:it.pos)
                        res.emplace_back(ACT_MOVE,sr+dr*cnt,sc+dc*cnt);
                    return res;
                }
        }
    return {};
}
model vcf_model[]={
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
    vct_deadline=chrono::steady_clock::now()+chrono::milliseconds(kVctTimeLimitMs);
    // vct_nodes_ = 0;
    Board mp1(mp);
    return vct_impl(mp1,dep,color,Hash);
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
    // cout<<"check_points1"<<endl;
    auto res=check_Four_cand(mp,color,cand);
    if(res.type!=ACT_JUMP){
        auto [ignore,r,c]=res;
        zobristhash.Insert(Hash,{r,c});
        return res;
    }
    if(dep==0) return {ACT_JUMP,-1,-1};
    // cout<<"check_points2"<<endl;
    res=check_Four_cand(mp,3-color,cand);
    if(res.type!=ACT_JUMP){
        auto [ignore,r,c]=res;
        mp[r][c]=color;
        res=check_Four_at(mp,r,c,color);
        if(res.type!=ACT_JUMP){
            auto [ignore,mr,mc]=res;
            mp[mr][mc]=3-color;
            res=vct_impl(mp,dep-1,color,zobristhash.Add(zobristhash.Add(Hash,r,c,color),mr,mc,3-color));
            mp[mr][mc]=Chess_status::Empty;
            if(res.type!=ACT_JUMP){
                mp[r][c]=Chess_status::Empty;
                zobristhash.Insert(Hash,{r,c});
                return {ACT_MOVE,r,c};
            }
        }
        // cout<<"check_points3"<<endl;
        auto res1=check_live_Three1(mp,color);
        if(res1.empty()){
            mp[r][c]=Chess_status::Empty;
            return {ACT_JUMP,-1,-1};
        }
        // cout<<"check_points4"<<endl;
        for(auto &[ignore,mr,mc]:res1){
            mp[mr][mc]=3-color;
            res=vct_impl(mp,dep-1,color,zobristhash.Add(zobristhash.Add(Hash,r,c,color),mr,mc,3-color));
            mp[mr][mc]=Chess_status::Empty;
            if(res.type==ACT_JUMP){
                mp[r][c]=Chess_status::Empty;
                return {ACT_JUMP,-1,-1};
            }
        }
        // cout<<"check_points5"<<endl;
        mp[r][c]=Chess_status::Empty;
        zobristhash.Insert(Hash,{r,c});
        return {ACT_MOVE,r,c};
    }
    // cout<<"check_points6"<<endl;
    res=_check_live_Three(mp,color);
    if(res.type!=ACT_JUMP){
        auto [ignore,r,c]=res;
        zobristhash.Insert(Hash,{r,c});
        return res;
    }
    // cout<<"check_points7"<<endl;
    for(auto &[r,c]:cand){
        if(mp[r][c]!=Chess_status::Empty) continue;
        mp[r][c]=color;
        res=check_Four_at(mp,r,c,color);
        if(res.type!=ACT_JUMP){
            auto [ignore,mr,mc]=res;
            mp[mr][mc]=3-color;
            res=vct_impl(mp,dep-1,color,zobristhash.Add(zobristhash.Add(Hash,r,c,color),mr,mc,3-color));
            mp[mr][mc]=mp[r][c]=Chess_status::Empty;
            if(res.type!=ACT_JUMP){
                zobristhash.Insert(Hash,{r,c});
                return {ACT_MOVE,r,c};
            }
        }
        mp[r][c]=Chess_status::Empty;
    }
    // cout<<"check_points8"<<endl;
    res=_check_live_Three(mp,3-color);
    if(res.type!=ACT_JUMP) return {ACT_JUMP,-1,-1};
    // cout<<"check_points9"<<endl;
    for(auto &[r,c]:cand){
        if(mp[r][c]!=Chess_status::Empty) continue;
        mp[r][c]=color;
        auto res1=check_live_Three1_at(mp,r,c,color);
        if(res1.empty()){
            mp[r][c]=Chess_status::Empty;
            continue;
        }
        bool flag=1;
        // cout<<"check_points10"<<endl;
        for(auto &[ignore,mr,mc]:res1){
            mp[mr][mc]=3-color;
            res=vct_impl(mp,dep-1,color,zobristhash.Add(zobristhash.Add(Hash,r,c,color),mr,mc,3-color));
            mp[mr][mc]=Chess_status::Empty;
            if(res.type==ACT_JUMP){
                mp[r][c]=Chess_status::Empty;
                flag=0;
                break;
            }
            if(chrono::steady_clock::now()>vct_deadline){
                mp[r][c]=Chess_status::Empty;
                return {ACT_JUMP,-1,-1};
            }
        }
        // cout<<"check_points11"<<endl;
        mp[r][c]=Chess_status::Empty;
        if(flag){
            zobristhash.Insert(Hash,{r,c});
            return {ACT_MOVE,r,c};
        }
        if(chrono::steady_clock::now()>vct_deadline)
            return {ACT_JUMP,-1,-1};
    }
    // cout<<"check_points12"<<endl;
    return {ACT_JUMP,-1,-1};
}
model db_thr_model[]={
    {{0,0,0,1,1,0},{{1,{}}}},
    {{0,0,0,1,1,0},{{2,{}}}},
    {{0,0,1,1,0,0},{{1,{}}}},
    {{0,0,1,0,1,0},{{1,{}}}},
    {{0,0,1,0,1,0},{{3,{}}}},
    {{0,1,0,0,1,0},{{2,{}}}},
};
bool AI_basic::check_db_thr(const Board &mp,int r,int c,int color)const{
    for(int i=0;i<3;++i)
        for(auto &it:db_thr_model){
            int pos=it.pos[0].first;
            int len=it.model.size();
            if(check_model(mp,r-pos*dirs[i][0],c-pos*dirs[i][1],dirs[i][0],dirs[i][1],it.model,color,0)||
            check_model(mp,r-(len-pos-1)*dirs[i][0],c-(len-pos-1)*dirs[i][1],dirs[i][0],dirs[i][1],it.model,color,1))
                for(int j=i+1;j<4;++j)
                    for(auto &jt:db_thr_model){
                        int jpos=jt.pos[0].first;
                        int jlen=jt.model.size();
                        if(check_model(mp,r-jpos*dirs[j][0],c-jpos*dirs[j][1],dirs[j][0],dirs[j][1],jt.model,color,0)||
                        check_model(mp,r-(jlen-jpos-1)*dirs[j][0],c-(jlen-jpos-1)*dirs[j][1],dirs[j][0],dirs[j][1],jt.model,color,1))
                            return 1;
                    }
        }
    return 0;
}
Action AI_basic::double_three(Board &mp,int color)const{
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&check_db_thr(mp,r,c,color))
                return {ACT_MOVE,r,c};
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
    
    cerr<<"start my check_live_Three"<<endl;
    res=check_live_Three(mp,color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find my check_live_Three"<<endl;

    cerr<<"start duishou check_live_Three"<<endl;
    res=check_live_Three(mp,3-color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find duishou check_live_Three"<<endl;

    cerr<<"start my double_three"<<endl;
    res=double_three(mp,color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find my double_three"<<endl;

    cerr<<"start my vcf"<<endl;
    res=vcf(mp,vcfDepth_,color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find my vcf"<<endl;

    cerr<<"start duishou double_three"<<endl;
    res=double_three(mp,3-color);
    if(res.type!=ACT_JUMP) return res;
    cerr<<"not find duishou double_three"<<endl;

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
