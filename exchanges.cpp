#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <vector>
#include <stdexcept>
#include <string>
// Decide whether a 148-point seed can gain at least one point by a bounded exchange.
using namespace std;
const int Board=75;
using Mask = array<uint64_t,3>;
struct Point{int x,y;};
struct Candidate{Point p; vector<pair<int,int>> blockers; Mask involved{};};
struct RemovalSet{Mask bits{};int size=0;};
bool contains(const Mask&unhit,int x){return unhit[x/64]&(1ULL<<(x%64));}
void remove_old(RemovalSet& removed,int x){if(!contains(removed.bits,x)){removed.bits[x/64]|=1ULL<<(x%64);removed.size++;}}
long long determinant(Point a,Point b,Point c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);}
using SiteList=vector<int>;
vector<Candidate> candidates;
vector<Point> seed;
array<int,Board> seed_rows{},seed_cols{};
int insertion_target, removal_limit;
long long search_nodes=0;
// A site needs one old endpoint removed from each of its disjoint blocking pairs.
bool feasible(int a,const RemovalSet& removed){
 const auto& c=candidates[a];
 int remaining=removal_limit-removed.size;
 int needed=c.blockers.size();
 for(int k=0;k<3;k++) needed-=__builtin_popcountll(c.involved[k]&removed.bits[k]);
 if(needed>remaining)return false;
 int unhit=0;
 for(auto [i,j]:c.blockers)if(!contains(removed.bits,i)&&!contains(removed.bits,j)&&++unhit>remaining)return false;
 return true;
}
// A pair of inserted sites forces the removal of every old point on their line.
bool compatible(int a,const vector<int>& selected,RemovalSet& removed){
 auto p=candidates[a].p;
 for(size_t j=0;j<selected.size();j++){
  auto q=candidates[selected[j]].p;
  for(size_t i=0;i<j;i++)if(determinant(p,q,candidates[selected[i]].p)==0)return false;
  for(size_t i=0;i<seed.size();i++)if(determinant(p,q,seed[i])==0)remove_old(removed,i);
  if(removed.size>removal_limit)return false;
 }
 return true;
}
bool search(SiteList options,vector<int>& chosen,const RemovalSet& removed);
// Branch on the two ways to destroy each surviving blocker of the new site.
bool cover(int a,int e,const SiteList& options,vector<int>& chosen,const RemovalSet& removed){
 if(removed.size>removal_limit)return false;
 auto& pairs=candidates[a].blockers;
 while(e<(int)pairs.size()){
  auto [i,j]=pairs[e++];
  if(!contains(removed.bits,i)&&!contains(removed.bits,j)){
   if(removed.size==removal_limit)return false;
   RemovalSet next=removed;remove_old(next,i);if(cover(a,e,options,chosen,next))return true;
   next=removed;remove_old(next,j);return cover(a,e,options,chosen,next);
  }
 }
 if((int)chosen.size()==insertion_target){
  cout<<"found "<<removed.size<<" removals; exterior:";
  for(int j:chosen)cout<<" "<<candidates[j].p.x<<","<<candidates[j].p.y;
  cout<<"; removed:";
  for(int j=0;j<(int)seed.size();j++)if(contains(removed.bits,j))cout<<" "<<seed[j].x<<","<<seed[j].y;
  cout<<endl;
  return true;
 }
 return search(options,chosen,removed);
}
bool search(SiteList options,vector<int>& chosen,const RemovalSet& removed){
 ++search_nodes;
 options.erase(remove_if(options.begin(),options.end(),[&](int a){return !feasible(a,removed);}),options.end());
 if(int(chosen.size()+options.size())<insertion_target)return false;
 array<int,Board> rows=seed_rows,cols=seed_cols;
 for(int b=0;b<3;b++)for(uint64_t bits=removed.bits[b];bits;bits&=bits-1){
   int i=64*b+__builtin_ctzll(bits); --rows[seed[i].y]; --cols[seed[i].x];
 }
 for(int j:chosen){++rows[candidates[j].p.y];++cols[candidates[j].p.x];}
 // At insertion_target 149, total unused capacity over all rows, or over all columns, is one.
 // If a single empty line (or two singly occupied lines) contains no future addition,
 // its two empty slots would violate this bound. Branch on its candidate sites.
 array<int,Board> row_options{},col_options{};
 for(int j:options){++row_options[candidates[j].p.y];++col_options[candidates[j].p.x];}
 int best=int(options.size())+1, first=-1, second=-1, axis=0;
 auto anchor=[&](const array<int,Board>& counts,const array<int,Board>& available,int orientation){
   int a=-1,b=-1;
   for(int i=0;i<Board;i++){
     if(counts[i]==0 && available[i]<best){best=available[i];first=i;second=-1;axis=orientation;}
     if(counts[i]==1){
       if(a<0||available[i]<available[a]){b=a;a=i;}
       else if(b<0||available[i]<available[b])b=i;
     }
   }
   if(b>=0 && available[a]+available[b]<best){best=available[a]+available[b];first=a;second=b;axis=orientation;}
 };
 anchor(rows,row_options,0);anchor(cols,col_options,1);
 if(best==0)return false;
 size_t stop=0;
 if(first>=0){
   auto cut=stable_partition(options.begin(),options.end(),[&](int j){
     int coord=axis?candidates[j].p.x:candidates[j].p.y;return coord!=first&&coord!=second;
   });
   stop=cut-options.begin();
 }
 for(int j:options){++rows[candidates[j].p.y];++cols[candidates[j].p.x];}
 int row_gap=0,column_gap=0;
 for(int i=0;i<Board;i++){row_gap+=max(0,2-rows[i]);column_gap+=max(0,2-cols[i]);}
 while(options.size()>stop && int(chosen.size()+options.size())>=insertion_target && row_gap<=1 && column_gap<=1){
  int a=options.back();options.pop_back();
  if(--rows[candidates[a].p.y]<2)++row_gap;
  if(--cols[candidates[a].p.x]<2)++column_gap;
  RemovalSet next=removed;
  if(!compatible(a,chosen,next)||!feasible(a,next))continue;
  chosen.push_back(a);
  if(cover(a,0,options,chosen,next))return true;
  chosen.pop_back();
 }
 return false;
}
int main(int argc,char**argv){
 if(argc!=3)return 2;
 ifstream f(argv[1]);int x,y;char comma;
 while(f>>x>>comma>>y){
   if(comma!=',' || x<0 || x>75 || y<0 || y>75) throw runtime_error("invalid coordinates");
   if(x<Board && y<Board)seed.push_back({x,y});
 }
 for(auto p:seed){seed_rows[p.y]++;seed_cols[p.x]++;}
 if (seed.size()!=148 || !f.eof()) throw runtime_error("invalid source data");
 removal_limit=stoi(argv[2]);insertion_target=removal_limit+1;
 if(removal_limit<0 || removal_limit>148) throw runtime_error("removal_limit out of range");
 for(int j=0;j<148;j++) for(int i=0;i<j;i++){
   if(seed[i].x==seed[j].x && seed[i].y==seed[j].y) throw runtime_error("duplicate seed point");
   for(int k=0;k<i;k++) if(determinant(seed[i],seed[j],seed[k])==0) throw runtime_error("collinear seed points");
 }
 for(int x=0;x<Board;x++)for(int y=0;y<Board;y++){
  Candidate c{{x,y},{},{}};
  if(any_of(seed.begin(),seed.end(),[&](Point p){return p.x==x&&p.y==y;}))continue;
  for(int i=0;i<int(seed.size());i++){
   for(int j=0;j<i;j++)if(determinant(c.p,seed[i],seed[j])==0){
     if(contains(c.involved,i)||contains(c.involved,j)){cerr<<"bad seed";return 1;}
     c.blockers.emplace_back(i,j);
     for(int v:{i,j})c.involved[v/64]|=1ULL<<(v%64);
   }
   if(int(c.blockers.size())>removal_limit)break;
  }
  if(int(c.blockers.size())<=removal_limit)candidates.push_back(move(c));
 }
 sort(candidates.begin(),candidates.end(),[](const auto& a,const auto&b){return a.blockers.size()!=b.blockers.size()?a.blockers.size()<b.blockers.size():pair{a.p.x,a.p.y}<pair{b.p.x,b.p.y};});
 SiteList options(candidates.size()),chosen;iota(options.begin(),options.end(),0);
 bool solved=search(options,chosen,{});
 cout<<removal_limit<<" "<<insertion_target<<" "<<candidates.size()<<" "<<search_nodes<<" "<<solved<<endl;
}
