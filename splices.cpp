// Exact classification of coordinate insertions, deletions, and cyclic translations.
#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;
constexpr int side = 75;
struct Point { int x, y; };
using Triple = array<int, 3>;

int shifted(int value, int cut) {
    return value < cut ? value + side - cut : value - cut;
}

Triple conflict(const vector<Point>& points) {
    static array<array<int,149>,75> visited{}, previous{};
    static int64_t calls = 0;
    for (size_t i=0; i<points.size(); ++i) {
        // The stamp can exceed 2^31 during long replays. Clear before recycling it.
        if (++calls == 2000000000) { visited = {}; calls = 1; }
        for (size_t j=0; j<i; ++j) {
            int dx=points[i].x-points[j].x, dy=points[i].y-points[j].y;
            if (dx<0 || (dx==0 && dy<0)) { dx=-dx; dy=-dy; }
            int divisor=gcd(dx,dy);
            if (divisor==0) throw runtime_error("duplicate point");
            dx/=divisor;
            dy=74+dy/divisor;
            if (visited[dx][dy]==calls)
                return {int(i), int(j), previous[dx][dy]};
            visited[dx][dy]=int(calls);
            previous[dx][dy]=int(j);
        }
    }
    return {-1,-1,-1};
}

// Compares a sorted representation with all eight symmetries of the ordinary 75-grid.
array<vector<int>,8> canonical_seed;
void record_images(const vector<Point>& points) {
    for (auto p:points) for(int i=0;i<8;i++) {
        int x=(i&1)?74-p.x:p.x, y=(i&2)?74-p.y:p.y;
        if(i&4) swap(x,y);
        canonical_seed[i].push_back(75*y+x);
    }
    for(auto& image:canonical_seed) sort(image.begin(), image.end());
}
bool image_of_seed(const vector<Point>& points) {
    vector<int> id;
    for(auto p:points) id.push_back(75*p.y+p.x);
    sort(id.begin(),id.end());
    return find(canonical_seed.begin(),canonical_seed.end(),id)!=canonical_seed.end();
}
int extensions(vector<Point>& points) {
    array<int,side> rows{}, columns{};
    for (auto p:points) { ++rows[p.y]; ++columns[p.x]; }
    int count=0;
    for (int x=0; x<side; ++x) for (int y=0; y<side; ++y) {
        if (rows[y]>=2 || columns[x]>=2) continue;
        if (any_of(points.begin(),points.end(),[&](Point p){return p.x==x && p.y==y;})) continue;
        points.push_back({x,y});
        if (conflict(points)[0]<0) ++count;
        points.pop_back();
    }
    return count;
}

vector<Point> splice(const vector<Point>& seed,int row,int column,bool inserting) {
    vector<Point> points;
    for (auto p:seed) {
        if (inserting) points.push_back({p.x+(p.x>=column),p.y+(p.y>=row)});
        else if (p.x!=column && p.y!=row)
            points.push_back({p.x-(p.x>column),p.y-(p.y>row)});
    }
    return points;
}

// All cyclic shifts giving the same two coordinate differences as the current one.
bitset<side> same_differences(int a,int b,int c,int shift) {
    int d1=shifted(b,shift)-shifted(a,shift);
    int d2=shifted(c,shift)-shifted(a,shift);
    bitset<side> mask;
    for(int s=0;s<side;s++)
        if (shifted(b,s)-shifted(a,s)==d1 && shifted(c,s)-shifted(a,s)==d2)
            mask.set(s);
    return mask;
}

int cyclic_count(const vector<Point>& base, int& extended) {
    array<bitset<side>,side> untested;
    for (auto& row:untested) row.set();
    vector<Point> moved(base.size());
    int valid=0;
    for(int sx=0;sx<side;sx++) for(int sy=0;sy<side;sy++) {
        if (!untested[sx][sy]) continue;
        for(size_t i=0;i<base.size();i++)
            moved[i]={shifted(base[i].x,sx),shifted(base[i].y,sy)};
        auto [i,j,k]=conflict(moved);
        if(i<0) {
            ++valid;
            if(!image_of_seed(moved)) throw runtime_error("unexpected symmetry class");
            extended+=extensions(moved);
            continue;
        }
        auto mx=same_differences(base[i].x,base[j].x,base[k].x,sx);
        auto my=same_differences(base[i].y,base[j].y,base[k].y,sy);
        for(int x=sx;x<side;x++) if(mx[x]) untested[x]&=~my;
    }
    return valid;
}

int main(int argc,char**argv) {
    if(argc!=3) return 2;
    string mode=argv[2];
    if(mode!="basic" && mode!="high" && mode!="all") return 2;
    vector<Point> seed;
    int x,y;
    char comma;
    ifstream file(argv[1]);
    while(file>>x>>comma>>y) seed.push_back({x,y});
    if(seed.size()!=148 && seed.size()!=152) return 2;
    int n=int(seed.size()/2), stops=max(side,n);
    record_images(splice(seed,n<side?74:75,n<side?74:75,n<side));
    array<long long,151> tested{},valid{};
    int extended=0;
    for(int r=0;r<stops;++r) for(int c=0;c<stops;++c) {
        auto base=splice(seed,r,c,n<side);
        if(mode=="high" && base.size()!=149) continue;
        if(mode=="basic") {
            ++tested[base.size()];
            if(conflict(base)[0]<0) {
                ++valid[base.size()]; extended+=extensions(base);
            }
        } else {
            tested[base.size()]+=side*side;
            valid[base.size()]+=cyclic_count(base,extended);
        }
    }
    for (int size:{148,149}) cout<<size<<" "<<tested[size]<<" "<<valid[size]<<"\n";
    cout<<"extensions "<<extended<<"\n";
}
