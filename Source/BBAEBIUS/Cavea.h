#pragma once
namespace Sand {
// Centimetres. The risers and audience use one seating plan.
struct Tier {
    int rows, seats;
    double radius,base,tread,rise;
    double distance(int row)const{return radius+tread*row;}
    double height(int row)const{return base+rise*row;}
};
inline constexpr Tier Cavea[]={
    {12,44,12475,303,74,46},
    {14,52,13754,1144,75,51},
    {16,58,15242,2165,76,55}
};
inline constexpr int Sectors=22;
inline constexpr double BackWall=16840, Attic=3187;
inline bool passage(int tier,int row,int seat){
    const int n=Cavea[tier].seats;
    // Entrances widen near each landing and leave a narrow staircase above.
    const int width=row<4?3:1;
    if(seat<width||seat>=n-width)return true;
    return tier>0&&seat>=n/2-1&&seat<=n/2;
}
} // namespace Sand
