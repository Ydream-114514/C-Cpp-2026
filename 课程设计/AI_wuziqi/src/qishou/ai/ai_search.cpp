#include "common.h"
#include "ai_search.h"
#include "player_factory.h"

static PlayerRegistrar<AI_search,AI_searchConfig> reg_ai_search;

static const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
static const Score_type INF=1e18;
static const int kAbTimeLimitMs=3000;

Score_type AI_search::local_score(const Board &mp,int r,int c,int me)const{
    int r0=max(0,r-4),c0=max(0,c-4);
    int R=min(row-1,r+4)-r0+1,C=min(col-1,c+4)-c0+1;
    if(R==9&&C==9){
        for(int dr=0;dr<9;++dr)
            for(int dc=0;dc<9;++dc)
                ab_scratch[dr][dc]=mp[r0+dr][c0+dc];
        return calc(ab_scratch,me);
    }
    Board mp1(R,C);
    for(int dr=0;dr<R;++dr)
        for(int dc=0;dc<C;++dc)
            mp1[dr][dc]=mp[r0+dr][c0+dc];
    return calc(mp1,me);
}

int AI_search::cheap_score(const Board &mp,int r,int c,int me)const{
    int s=0;
    for(const auto &[dr,dc]:dirs){
        int c1=0,c2=0;
        for(int k=1;k<=4;++k){
            int nr=r+dr*k,nc=c+dc*k;
            if(mp.in(nr,nc)&&mp[nr][nc]==me) ++c1;
            else break;
        }
        for(int k=1;k<=4;++k){
            int nr=r-dr*k,nc=c-dc*k;
            if(mp.in(nr,nc)&&mp[nr][nc]==me) ++c2;
            else break;
        }
        int t=c1+c2;
        s+=t*t;
    }
    return s;
}

vector<tuple<int,int,Score_type>> AI_search::collection(Board &mp,int me)const{
    vector<tuple<int,int,Score_type>> st;
    st.reserve(row*col);
    for(int i=0;i<row;++i)
        for(int j=0;j<col;++j)
            if(check(mp,i,j))
                st.emplace_back(i,j,cheap_score(mp,i,j,me));
    static const auto cmp=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)>get<2>(b);
    };
    int m=min(K*2,(int)st.size());
    nth_element(st.begin(),st.begin()+m,st.end(),cmp);
    st.resize(m);
    for(auto &[i,j,s]:st){
        mp[i][j]=me;
        s=local_score(mp,i,j,me);
        mp[i][j]=Chess_status::Empty;
    }
    int k=min(K,(int)st.size());
    nth_element(st.begin(),st.begin()+k,st.end(),cmp);
    st.resize(k);
    sort(st.begin(),st.end(),cmp);
    return st;
}

Score_type AI_search::alpha_beta(Board &mp,unsigned long long Hash,Score_type alpha,Score_type beta,int dep,int max_depth,bool is_max)const{
    if(chrono::steady_clock::now()>ab_deadline){
        ab_timeout=true;
        return alpha;
    }
    Score_type a0=alpha,b0=beta;
    int rem=max_depth-dep,br=-1,bc=-1;
    if(const TTEntry *pe=zobristhash2.find_ptr(Hash)){
        TTEntry e=*pe;
        if(e.depth>=rem){
            if(e.flag==TT_EXACT) return e.score;
            if(e.flag==TT_LOWER) alpha=max(alpha,e.score);
            else beta=min(beta,e.score);
            if(alpha>=beta) return e.score;
        }
        br=e.r;bc=e.c;
    }
    if(dep==max_depth) return get_score(mp);
    int me=is_max?color:3-color;
    vector<tuple<int,int,Score_type>> st;
    if(const auto *pc=zobristhash1.find_ptr(Hash)) st=*pc;
    else{
        st=collection(mp,me);
        zobristhash1.Insert(Hash,st);
    }
    if(br>=0){
        for(int k=0;k<(int)st.size();++k)
            if(get<0>(st[k])==br&&get<1>(st[k])==bc){
                swap(st[0],st[k]);
                break;
            }
    }
    Score_type v;
    if(is_max){
        bool first=true;
        for(auto [i,j,ignore]:st){
            mp[i][j]=me;
            if(mp.check_win(i,j,me)){
                mp[i][j]=Chess_status::Empty;
                return Win_score-dep;
            }
            unsigned long long h=zobristhash1.Add(Hash,i,j,me);
            Score_type val;
            if(first){
                val=alpha_beta(mp,h,alpha,beta,dep+1,max_depth,0);
                first=false;
            }else{
                val=alpha_beta(mp,h,alpha,alpha+1,dep+1,max_depth,0);
                if(val>alpha&&val<beta)
                    val=alpha_beta(mp,h,alpha,beta,dep+1,max_depth,0);
            }
            mp[i][j]=Chess_status::Empty;
            if(ab_timeout) return alpha;
            if(val>alpha){
                alpha=val;
                br=i;bc=j;
            }
            if(alpha>=beta){
                v=alpha;
                zobristhash2.Insert(Hash,TTEntry(v,rem,TT_LOWER,br,bc));
                return v;
            }
        }
        v=alpha;
        int flag=(v<=a0)?TT_UPPER:TT_EXACT;
        zobristhash2.Insert(Hash,TTEntry(v,rem,flag,br,bc));
        return v;
    }else{
        bool first=true;
        for(auto [i,j,ignore]:st){
            mp[i][j]=me;
            if(mp.check_win(i,j,me)){
                mp[i][j]=Chess_status::Empty;
                return dep-Win_score;
            }
            unsigned long long h=zobristhash1.Add(Hash,i,j,me);
            Score_type val;
            if(first){
                val=alpha_beta(mp,h,alpha,beta,dep+1,max_depth,1);
                first=false;
            }else{
                val=alpha_beta(mp,h,beta-1,beta,dep+1,max_depth,1);
                if(val<beta&&val>alpha)
                    val=alpha_beta(mp,h,alpha,beta,dep+1,max_depth,1);
            }
            mp[i][j]=Chess_status::Empty;
            if(ab_timeout) return beta;
            if(val<beta){
                beta=val;
                br=i;bc=j;
            }
            if(alpha>=beta){
                v=beta;
                zobristhash2.Insert(Hash,TTEntry(v,rem,TT_UPPER,br,bc));
                return v;
            }
        }
        v=beta;
        int flag=(v>=b0)?TT_LOWER:TT_EXACT;
        zobristhash2.Insert(Hash,TTEntry(v,rem,flag,br,bc));
        return v;
    }
}
Action AI_search::a_b_search(Board &mp,vector<tuple<int,int,Score_type>> st)const{
    static const auto cmp=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)>get<2>(b);
    };
    zobristhash1.clear();
    zobristhash2.clear();
    int x=-1,y=-1;
    unsigned long long Hash=zobristhash1.computeHash(mp);
    ab_deadline=chrono::steady_clock::now()+chrono::milliseconds(kAbTimeLimitMs);
    ab_timeout=false;
    for(int max_dep=1;max_dep<=depth;++max_dep){
        Score_type max_score=-INF;
        int bx=-1,by=-1;
        for(auto &[i,j,s]:st){
            mp[i][j]=color;
            if(mp.check_win(i,j,color)){
                mp[i][j]=Chess_status::Empty;
                return {ACT_MOVE,i,j};
            }
            s=alpha_beta(mp,zobristhash1.Add(Hash,i,j,color),max_score,INF,0,max_dep,0);
            mp[i][j]=Chess_status::Empty;
            if(ab_timeout) break;
            if(s>max_score){
                max_score=s;
                bx=i;by=j;
            }
        }
        if(ab_timeout) break;
        x=bx;y=by;
        sort(st.begin(),st.end(),cmp);
    }
    if(x==-1) return Rand_step(mp);
    return{ACT_MOVE,x,y};
}
Action AI_search::a_b_search(const Board &board)const{
    auto mp=board;
    auto st=collection(mp,color);
    return a_b_search(mp,st);
}
Action AI_search::compare(Board &mp,vector<pair<int,int>> points)const{
    vector<tuple<int,int,Score_type>> st;
    Board mp1(mp.get_size());
    for(auto &[r,c]:points)
        mp1[r][c]=1;
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp[r][c]==Chess_status::Empty&&mp.check_win(r,c,color))
                mp1[r][c]=1;
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c)
            if(mp1[r][c]==1){
                mp1[r][c]=color;
                st.emplace_back(r,c,get_score(mp1));
                mp1[r][c]=Chess_status::Empty;
            }
    return a_b_search(mp,st);
}
Action AI_search::computeMove(Board mp)const{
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
        return a_b_search(mp);
    }
}