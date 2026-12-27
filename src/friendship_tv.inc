R"HLSL(
// Half a Loaf, One Shield. A silent 24-second short for the living-room TV.
float tvBox(float2 p,float2 halfSize){
    float2 q=abs(p)-halfSize;
    return max(q.x,q.y);
}
#define INK(D,C) col=lerp(col,C,1-smoothstep(-aa,aa,D))
float3 friendshipShow(float2 uv,float t){
    float2 p=float2((uv.x-.5)*1.815,uv.y);
    float aa=max(.001,.55*fwidth(p.y));
    float3 dark=float3(.13,.09,.18),gold=float3(1,.78,.25),red=float3(.87,.16,.20);
    float3 steel=float3(.71,.83,.91),green=float3(.09,.53,.39),skin=float3(1,.77,.54);
    float rain=smoothstep(9,11,t)*(1-smoothstep(15,17,t));
    float evening=smoothstep(15,20,t);
    float walk=smoothstep(18,19,t);
    float travel=smoothstep(18,24,t);
    float x=p.x+.74*travel;
    float3 top=lerp(float3(.29,.72,.90),float3(.62,.31,.58),evening);
    float3 col=lerp(float3(1,.83,.53),top,smoothstep(.34,1,p.y));
    INK(length(p-float2(-.56,.79-.21*evening))-.108,float3(1,.94,.66));
    float2 cloud=float2(frac((x+t*.052)/1.31)*1.31-.655,p.y-.82);
    INK(min(tvOval(cloud,0,float2(.19,.04)),length(cloud-float2(.03,.043))-.074),float3(1,.97,.88));
    col=lerp(col,float3(.29,.35,.51),.86*rain);
    INK(p.y-.49-.073*sin(6*x)-.039*cos(11*x),float3(.22,.45,.48));
    // Three towers with pennant, arched gate and lit windows.
    float2 castle=p-float2(.64-.37*travel,.44);
    float3 stone=lerp(float3(.67,.60,.61),float3(.34,.26,.42),evening);
    INK(tvBox(castle,float2(.188,.12)),stone);
    float2 tower=float2(abs(castle.x)-.146,castle.y);
    if(abs(castle.x)<.073)tower=float2(castle.x,castle.y-.094);
    INK(tvBox(tower-float2(0,.085),float2(.05,.125)),stone+.1);
    INK(tvBox(tower-float2(0,.144),float2(.013,.034)),lerp(dark,gold,evening));
    INK(max(.209-tower.y,tower.y-.327+abs(tower.x)*1.73),red*.83);
    INK(tvStroke(castle,float2(0,.403),float2(0,.513),.006),dark);
    INK(max(abs(castle.y-.488)-.025+castle.x*.19,abs(castle.x-.055)-.055),red);
    INK(min(length(castle-float2(0,.036))-.042,tvBox(castle,float2(.042,.04))),dark);
    INK(p.y-.397-.063*sin(4*x-1),float3(.39,.65,.34));
    INK(p.y-.285-.025*sin(8*x),float3(.68,.79,.38));
    INK(p.y-.206,float3(.91,.65,.39));
    INK(p.y-.108,float3(.42,.62,.25));
    float2 daisy=float2(frac(x*4.5)-.5,p.y-.073);
    INK(length(daisy*float2(.222,1))-.017,gold);
    col*=1-rain*float3(.31,.22,.09);
    float meet=smoothstep(.2,3.6,t);
    float share=smoothstep(4,6,t);
    float eat=smoothstep(7,8.8,t);
    float lift=smoothstep(10.4,12.4,t)*(1-smoothstep(16,17.6,t));
    float2 center=float2(.23*travel,.155);
    float2 knight=center+float2(-.76+.527*meet+.073*lift,0);
    float2 friendPos=center+float2(.27-.07*meet-.04*lift,0);
    float2 shield=lerp(knight+float2(-.13,.17),center+float2(0,.636),lift);
    [unroll] for(int k=0;k<2;k++){
        bool metal=k==0;
        float2 base=metal?knight:friendPos;
        float stepping=(metal?1-smoothstep(3,3.6,t):0)+walk;
        float stride=sin(t*9)*stepping;
        float flip=metal?1:lerp(-1,1,walk);
        float2 q=p-base;
        INK(tvOval(q,0,float2(.15,.022)),float3(.51,.31,.22));
        [unroll] for(int j=-1;j<=1;j+=2){
            float2 foot=float2(j*(.049+.046*stride),.019+.028*max(0,j*stride));
            INK(tvStroke(q,float2(j*.042,.137),foot,.026),dark);
            INK(tvStroke(q,foot,foot+float2(.03*flip,0),.023),dark);
        }
        q.y-=.018*abs(stride)+.005*sin(t*4+k);
        float3 coat=metal?red:green;
        float crouch=metal?.047*(1-smoothstep(3.8,5,t)):0;
        q.y+=crouch;
        INK(tvStroke(q,float2(-flip*.06,.283),float2(-flip*(.15+.02*stride),.125),.052),coat*.72);
        float tunic=max(abs(q.y-.192)-.097,abs(q.x)-.091+.25*(q.y-.2));
        INK(tunic-.009,dark);
        INK(tunic,coat);
        INK(tvBox(q-float2(0,.158),float2(.104,.018)),dark);
        INK(tvBox(q-float2(.035*flip,.158),float2(.023,.016)),gold);
        float2 h=q-float2(0,.373);
        if(metal){
            INK(tvStroke(h,float2(0,.102),float2(-.116,.145+.012*sin(7*t)),.033),red);
            INK(length(h)-.13,dark);
            INK(length(h)-.119,steel);
            INK(tvBox(h-float2(.03,-.004),float2(.096,.03)),dark);
            INK(tvBox(h-float2(.07,0),float2(.011,.015)),gold);
            INK(tvBox(h-float2(.025,-.064),float2(.092,.027)),float3(.39,.51,.64));
            for(int v=0;v<3;v++) {INK(tvBox(h-float2(.043+v*.026,-.064),float2(.006,.015)),dark);}
        }else{
            INK(tvStroke(h,float2(-.05*flip,.073),float2(-.145*flip,.094),.038),green);
            INK(length(h)-.138,dark);
            INK(length(h)-.128,green);
            INK(length(h-float2(.033*flip,-.018))-.087,skin);
            INK(length(h-float2(.061*flip,-.004))-.014,dark);
            INK(length(h-float2(.028*flip,-.046))-.014,float3(1,.44,.35));
        }
        float2 hand=lerp(float2(.068*flip,.205),float2(.175*flip,.258),share);
        hand=lerp(hand,float2(.087*flip,.321),eat);
        hand=lerp(hand,float2((.114+.045*stride)*flip,.177),smoothstep(8.8,9.6,t));
        if(metal)hand=lerp(hand,shield-float2(0,.04),lift);
        INK(tvStroke(q,float2(-.034,.234),hand,.033),dark);
        INK(tvStroke(q,float2(-.034,.234),hand,.023),metal?steel:green*.7);
        INK(length(q-hand)-.033,metal?steel:skin);
        if(t<8.8){
            float2 loaf=q-hand-float2(0,.045);
            if(metal){
                float2 start=friendPos+float2(-.125,.25);
                loaf=lerp(p-start,loaf,share);
            }
            float size=.068*(1-eat);
            INK(tvOval(loaf,0,float2(size+.001,size*.74+.001))-.007,dark);
            INK(tvOval(loaf,0,float2(size+.001,size*.74+.001)),gold);
            INK(tvStroke(loaf,float2(-.012,0),float2(.003,.027),.007),float3(.72,.32,.09));
        }
    }
    float2 sh=p-shield;
    float2 extent=lerp(float2(.091,.117),float2(.405,.055),lift);
    INK(tvOval(sh,0,extent)-.009,dark);
    INK(tvOval(sh,0,extent),gold);
    INK(tvOval(sh,0,extent*.79),float3(.19,.33,.61));
    INK(length(sh)-.033,gold);
    if(rain>0 && (p.y>shield.y || abs(sh.x)>extent.x)){
        float2 drop=frac(float2((p.x-.17*p.y)*21,p.y*5+t*6+floor((p.x-.17*p.y)*21)*.47));
        if(drop.x<.095 && drop.y<.29)col=lerp(col,float3(.79,.92,1),rain*.7);
    }
    float joy=smoothstep(16.7,17.2,t)*(1-smoothstep(19.4,20,t));
    float2 heart=p-center-float2(0,.585+.085*joy);
    heart.x=abs(heart.x);
    if(joy>0){INK(tvStroke(heart,float2(0,-.04*joy),float2(.045,.02)*joy,.043*joy),red);}
    return col*smoothstep(0,.27,t)*(1-smoothstep(23.5,24,t));
}
#undef INK
)HLSL"
