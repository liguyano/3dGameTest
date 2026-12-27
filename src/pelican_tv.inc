R"HLSL(
// Seaside cycle. Coordinates on the television are measured in screen heights.
float tvOval(float2 p,float2 center,float2 size){
    return (length((p-center)/size)-1)*min(size.x,size.y);
}
float tvStroke(float2 p,float2 a,float2 b,float width){
    float2 d=b-a;
    return length(p-a-d*saturate(dot(p-a,d)/max(dot(d,d),.000001)))-width;
}
float3 pelicanShow(float2 uv,float t){
    float2 p=float2((uv.x-.5)*1.815,uv.y);
    float aa=max(.001,.6*fwidth(p.y));
    float3 ink=float3(.07,.13,.22),white=float3(1,.99,.91),red=float3(.96,.21,.16);
    float3 orange=float3(1,.53,.07),gold=float3(1,.78,.17);
    float3 col=lerp(float3(1,.89,.62),float3(.23,.76,.96),smoothstep(.32,1,p.y));
    float d;
#define PAINT(S,C) col=lerp(col,C,1-smoothstep(-aa,aa,S))
    PAINT(length(p-float2(-.6,.78))-.115,gold);
    float2 cloud=float2(frac((p.x+t*.074)/1.25)*1.25-.62,p.y-.81);
    d=min(tvOval(cloud,float2(0,0),float2(.16,.035)),length(cloud-float2(.02,.026))-.065);
    PAINT(min(d,length(cloud-float2(-.066,.018))-.043),white);
    float coast=p.x+.15*t;
    PAINT(p.y-.44-.036*sin(6*coast)-.04*sin(13*coast),float3(.22,.61,.59));
    PAINT(p.y-.41,float3(.08,.64,.81));
    float2 waves=float2(frac((p.x+.31*t+floor(p.y*36)*.31)*3),frac(p.y*36));
    if(p.y<.41 && waves.x<.4 && waves.y<.16)col=float3(.51,.91,.95);
    PAINT(p.y-.255,float3(.43,.78,.38));
    PAINT(p.y-.185,float3(.99,.82,.57));
    PAINT(p.y-.16,float3(.76,.47,.31));
    PAINT(p.y-.145,float3(.95,.69,.44));
    float phase=t*6.2831853;
    float road=frac((p.x+phase*.29)/.61);
    if(road<.54 && abs(p.y-.047)<.009)col=white;
    p.x-=.07*sin(phase*.25);
    PAINT(tvOval(p,float2(0,.094),float2(.54,.028)),float3(.63,.36,.27));
    float2 rear=float2(-.31,.245),front=float2(.31,.245),hub=float2(-.04,.246);
    float2 seat=float2(-.16,.454),bar=float2(.215,.457);
    float2 pedal=.074*float2(cos(phase),-sin(phase));
    float bob=.013*sin(phase*2);
    float2 hip=seat+float2(.02,.057+bob);
    float2 knee=hip+float2(.145,-.092)-pedal*.54;
    PAINT(min(tvStroke(p,hip,knee,.016),tvStroke(p,knee,hub-pedal,.015)),float3(.81,.33,.075));
    float2 wheel=p-(p.x<0?rear:front);
    float radius=length(wheel);
    if(radius<.142){
        float spoke=abs(sin(5*(atan2(wheel.y,wheel.x)+phase*2)))*radius;
        PAINT(spoke-.009,float3(.96,.96,.82));
    }
    PAINT(abs(radius-.143)-.018,ink);
    PAINT(abs(radius-.127)-.005,white);
    PAINT(radius-.024,ink);
    d=min(tvStroke(p,rear,seat,.012),tvStroke(p,rear,hub,.012));
    d=min(d,min(tvStroke(p,hub,bar,.014),tvStroke(p,seat,bar,.013)));
    d=min(d,min(tvStroke(p,seat,hub,.012),tvStroke(p,bar,front,.013)));
    PAINT(d-.005,ink);
    PAINT(d,red);
    PAINT(tvStroke(p,bar,float2(.187,.56),.012),ink);
    PAINT(tvStroke(p,float2(.12,.56),float2(.225,.56),.014),ink);
    PAINT(tvStroke(p,seat-float2(.07,0),seat+float2(.055,0),.021),ink);
    PAINT(length(p-hub)-.038,ink);
    PAINT(tvStroke(p,hub,hub+pedal,.012),white);
    float2 foot=hub+pedal;
    knee=hip+float2(.145,-.092)+pedal*.54;
    d=min(tvStroke(p,hip,knee,.016),tvStroke(p,knee,foot,.014));
    PAINT(d-.006,ink);
    PAINT(d,orange);
    PAINT(tvOval(p,foot+float2(.025,.012),float2(.061,.021)),orange);
    PAINT(tvStroke(p,foot-float2(.033,.009),foot+float2(.04,-.009),.009),ink);
    float2 q=p-float2(0,bob);
    // White pelican with a trailing scarf, pouch and swept-back crest.
    float2 head=float2(.065+.016*cos(phase),.784);
    float2 neck=float2(-.025,.64);
    d=tvStroke(q,float2(-.05,.665),float2(-.32,.70+.02*sin(phase)),.024);
    PAINT(d,red);
    PAINT(tvStroke(q,float2(-.28,.605),float2(-.4,.65),.035),ink);
    d=min(tvOval(q,float2(-.144,.58),float2(.193,.111)),tvStroke(q,neck,head,.075));
    d=min(d,length(q-head)-.111);
    d=min(d,tvStroke(q,head+float2(-.02,.079),head+float2(-.119,.138),.017));
    PAINT(d-.009,ink);
    PAINT(d,white);
    PAINT(tvStroke(q,float2(-.089,.66),float2(.048,.623),.022),red);
    d=tvStroke(q,float2(-.168,.583),float2(.158,.56-bob),.042);
    PAINT(d-.009,ink);
    PAINT(d,float3(.81,.89,.95));
    PAINT(tvOval(q,float2(-.195,.58),float2(.093,.054)),white);
    float2 face=q-head;
    d=max(tvOval(face,float2(.223,-.013),float2(.192,.106)),face.y+.012);
    PAINT(d-.009,ink);
    PAINT(d,orange);
    d=tvStroke(face,float2(.06,0),float2(.425,-.009),.025);
    PAINT(d-.007,ink);
    PAINT(d,gold);
    PAINT(tvOval(face,float2(.023,.034),float2(.020,.025)),ink);
    PAINT(length(face-float2(.03,.042))-.007,white);
    PAINT(tvOval(face,float2(-.022,-.012),float2(.031,.014)),float3(1,.62,.51));
#undef PAINT
    return col;
}
)HLSL"
