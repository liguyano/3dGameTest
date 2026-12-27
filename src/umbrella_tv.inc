R"HLSL(
// The Red Umbrella. A rainy courtyard, closing shoji, then wet steps inside.
#define LAYER(D,C) col=lerp(col,C,1-smoothstep(-aa,aa,D))
float3 umbrellaShow(float2 uv,float t){
    float2 p=float2((uv.x-.5)*1.815,uv.y);
    float aa=max(.001,.55*fwidth(p.y));
    float3 ink=float3(.032,.024,.075),wood=float3(.16,.075,.10);
    float3 moon=float3(.96,.96,.80),scarlet=float3(.92,.075,.145);
    float approach=smoothstep(2,11,t);
    float shut=smoothstep(10.5,12.6,t);
    float inside=smoothstep(19,20,t);
    float dark=smoothstep(17.7,18.6,t)*(1-smoothstep(19.5,21,t));
    float zoom=smoothstep(22,26.7,t);
    float2 q=p-float2(.33,.763);
    float3 col=lerp(float3(.42,.76,.80),float3(.044,.07,.22),p.y);
    col+=float3(.18,.24,.25)*exp(-6*length(q));
    LAYER(length(q)-.097,moon);
    float x=p.x+.038*t;
    float mist=sin(x*11)+.5*cos(x*25);
    LAYER(p.y-.53-.035*mist,float3(.21,.38,.52));
    // Distant cypresses and gate reflected in the wet path.
    float tree=abs(frac(p.x*7)-.5);
    LAYER(p.y-.67+.46*tree-.065*sin(floor(p.x*7)*14),float3(.06,.19,.265));
    q=p-float2(-.29,.44);
    float d=tvBox(float2(abs(q.x)-.116,q.y-.081),float2(.016,.153));
    d=min(d,tvBox(q-float2(0,.17),float2(.163,.014)));
    d=min(d,tvBox(q-float2(0,.232+q.x*q.x*.7),float2(.205,.024)));
    LAYER(d,float3(.37,.078,.13));
    LAYER(p.y-.411,float3(.19,.38,.45));
    float ripple=sin(150*p.y+3*t+sin(15*p.x));
    if(p.y<.411)col+=float3(.22,.34,.35)*exp(-10*abs(p.x-.33+.08*ripple));
    float rainX=(p.x-.16*p.y)*31;
    float2 drop=frac(float2(rainX,p.y*4+t*4+floor(rainX)*.353));
    if(drop.x<.07 && drop.y<.32)col+=float3(.12,.18,.22);
    // The two panels close over the garden.
    float gap=.63*(1-shut);
    float panel=abs(p.x)-gap;
    if(panel>0){
        col=lerp(float3(.43,.58,.67),float3(.14,.18,.36),p.y);
        col+=.19*exp(-6*length(p-float2(.33,.76)));
        float2 lattice=abs(frac(float2(panel*6,(p.y-.3)*7))-.5);
        if(max(lattice.x,lattice.y)>.455)col*=.47;
        LAYER(panel-.024,wood);
        LAYER(tvBox(float2(panel-.064,p.y-.53),float2(.013,.049)),ink);
    }
    LAYER(abs(p.y-.298)-.02,wood);
    LAYER(p.y-.295,ink);
    if(p.y<.281){
        col=float3(.42,.29,.27)*(.62+.38*p.y/.28);
        float boards=frac(p.x/(1.4-p.y*3)*4);
        if(boards<.022)col*=.42;
        col+=float3(.09,.14,.22)*exp(-6*abs(p.x-.17));
    }
    LAYER(.91-p.y,wood);
    LAYER(.66-abs(p.x),wood);
    LAYER(abs(abs(p.x)-.655)-.026,ink);
    // Five alternating footprints lead from the closed doors to the viewer.
    [unroll] for(int i=0;i<5;i++){
        float f=float(i);
        float2 foot=p-float2((i%2==0?1:-1)*(.036+.012*f),.254-.052*f);
        float wet=smoothstep(13+.91*f,13.3+.91*f,t);
        float size=.009+.003*f;
        float mark=min(tvOval(foot,0,float2(size*1.32,size)),length(foot-float2(0,.017))-.72*size);
        col=lerp(col,ink,wet*(1-smoothstep(-aa,aa,mark)));
    }
    float lamp=(1-dark)*(.94+.05*sin(8*t)+.01*cos(23*t));
    q=p-float2(-.763+.018*sin(2*t),.624);
    col+=lamp*float3(.82,.27,.035)*exp(-6*length(q));
    LAYER(tvBox(q-float2(0,.261),float2(.006,.17)),ink);
    LAYER(tvBox(q,float2(.045,.148)),ink);
    LAYER(tvOval(q,0,float2(.082,.135)),lerp(wood,float3(1,.57,.15),lamp));
    if(tvOval(q,0,float2(.082,.135))<0 && frac(q.y*38)<.14)col*=.67;
    col*=1-.72*dark;
    // The same umbrella is now on the near side of the paper doors.
    float scale=lerp(.26,.83,approach)+inside*(.29+1.36*zoom);
    float2 center=float2(-.31*(1-approach)+.018*sin(3*t),.433+.15*approach+.043*inside-.124*zoom);
    float2 g=(p-center)/scale;
    float3 background=col;
    float wind=.012*sin(24*g.x+3*t);
    float robe=max(abs(g.x)-.081+.19*g.y,abs(g.y+.197)-.166+wind);
    LAYER(robe,float3(.78,.84,.82));
    LAYER(tvStroke(g,float2(-.082,-.09),float2(.086,-.263),.012),scarlet);
    LAYER(tvStroke(g,float2(.082,-.09),float2(-.086,-.263),.012),ink);
    float hair=max(abs(g.x)-.133-.014*sin(32*g.y+2*t),abs(g.y+.023)-.171+wind);
    LAYER(min(hair,length(g-float2(0,.085))-.136),ink);
    LAYER(tvOval(g,float2(0,.044),float2(.081,.107)),float3(.91,.92,.81));
    LAYER(tvStroke(g,float2(-.152,-.21),float2(-.152,.229),.009),ink);
    float brim=.075+.098*inside+.03*g.x;
    float top=.31-1.21*g.x*g.x;
    float canopy=max(g.y-top,brim-g.y+.01*cos(51*g.x));
    LAYER(canopy-.009,ink);
    float rib=abs(frac(1.85*g.x/max(.02,.329-g.y))-.5);
    LAYER(canopy,scarlet*(.77+.23*smoothstep(.08,.29,g.y))*(rib>.46?.64:1));
    LAYER(length(g-float2(0,.311))-.018,ink);
    float openEyes=smoothstep(23.8,25,t);
    float2 eye=float2(abs(g.x)-.036,g.y-.057);
    LAYER(tvOval(eye,0,float2(.015,.002+.016*openEyes)),ink);
    LAYER(length(eye)-.007*openEyes,scarlet);
    if(!inside && (abs(p.x)>gap || p.y<.318))col=background;
    col=lerp(background,col,smoothstep(.3,1.6,t)*(1-dark));
    col*=1-.41*smoothstep(.48,1.02,length(p-float2(0,.5)));
    return col*smoothstep(0,.6,t)*(1-smoothstep(26.7,27.45,t));
}
#undef LAYER
)HLSL"
