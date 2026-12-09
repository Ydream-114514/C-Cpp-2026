#include "common.h"
#include "ai_search.h"
#include "player_factory.h"

static PlayerRegistrar<AI_search,AI_searchConfig> reg_ai_search;

static const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};

Score_type AI_search::local_score(const Board &mp,int r,int c,int me)const{
    Score_type total=0;
    for(auto& [dr,dc]:dirs){
        int cnt=1,lcnt=0,rcnt=0;
        for(int s=1;s<=4;++s){
            int nr=r+dr*s,nc=c+dc*s;
            if(!mp.in(nr,nc)) break;
            if(mp[nr][nc]==me) ++cnt;
            else{
                if(mp[nr][nc]==Chess_status::Empty) ++rcnt;
                break;
            }
        }
        for(int s=1;s<=4;++s){
            int nr=r-dr*s,nc=c-dc*s;
            if(!mp.in(nr,nc)) break;
            if(mp[nr][nc]==me) ++cnt;
            else{
                if(mp[nr][nc]==Chess_status::Empty) ++lcnt;
                break;
            }
        }
        total+=patternScore(cnt,lcnt,rcnt);
    }
    return total;
}

vector<tuple<int,int,Score_type>> AI_search::collection(Board &mp,int me,bool flag)const{
    vector<tuple<int,int,Score_type>> st;
     for(int i=0;i<row;++i)
        for(int j=0;j<col;++j)
            if(check(mp,i,j)){
                mp[i][j]=me;
                st.emplace_back(i,j,local_score(mp,i,j,me)*2.f+get_score(mp)*0.5f);
                mp[i][j]=Chess_status::Empty;
            }
    int k=min(K,(int)st.size());
    static const auto cmp1=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)>get<2>(b);
    };
    static const auto cmp2=[](const tuple<int,int,Score_type> &a,const tuple<int,int,Score_type> &b){
        return get<2>(a)<get<2>(b);
    };
    if(flag){
        nth_element(st.begin(),st.begin()+k,st.end(),cmp1);
        st.resize(k);
        sort(st.begin(),st.end(),cmp1);
    }else{
        nth_element(st.begin(),st.begin()+k,st.end(),cmp2);
        st.resize(k);
        sort(st.begin(),st.end(),cmp2);
    }
    return st;
}

Score_type AI_search::alpha_beta(Board &mp,Score_type alpha,Score_type beta,int dep,bool is_max)const{
    if(dep==depth) return get_score(mp);
    int me=is_max?color:3-color;
    auto st=collection(mp,me,is_max);
    if(is_max){
        for(auto [i,j,ignore]:st){
            mp[i][j]=me;
            if(mp.check_win(i,j,me)){
                mp[i][j]=Chess_status::Empty;
                return Win_score-dep;
            }else alpha=max(alpha,alpha_beta(mp,alpha,beta,dep+1,0));
            mp[i][j]=Chess_status::Empty;
            if(alpha>=beta) return alpha;
        }
        return alpha;
    }else{
        for(auto [i,j,ignore]:st){
            mp[i][j]=me;
            if(mp.check_win(i,j,me)){
                mp[i][j]=Chess_status::Empty;
                return dep-Win_score;
            }else beta=min(beta,alpha_beta(mp,alpha,beta,dep+1,1));
            mp[i][j]=Chess_status::Empty;
            if(alpha>=beta) return beta;
        }
        return beta;
    }
}
Action AI_search::a_b_search(const Board &board)const{
    auto mp=board;
    auto st=collection(mp,color,1);
    int x=-1,y=-1;
    Score_type max_score=-1e18;
    for(auto [i,j,ignore]:st){
        mp[i][j]=color;
        if(mp.check_win(i,j,color)){
            mp[i][j]=Chess_status::Empty;
            return {ACT_MOVE,i,j};
        }
        Score_type score=alpha_beta(mp,-1e18,1e18,0,0);
        mp[i][j]=Chess_status::Empty;
        if(score>max_score){
            max_score=score;
            x=i;y=j;
        }
    }
    if(x==-1) return Rand_step(board);
    return{ACT_MOVE,x,y};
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