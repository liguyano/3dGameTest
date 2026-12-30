// House-local coordinates. The lower three treads fit below the new deck.
// Its edge clears the next riser by more than the player's collision radius.
void buildBathroom(){
    constexpr float deck=2.20f;
    wood(2.8f,2.92f,deck,1.98f,.20f,4.78f-deck);
    wood(2.8f,5.94f,-4.78f,1.98f,.09f,6.98f,false);

    // Enclose the stair opening. Finish the stair-facing wall with cedar battens.
    plaster(2.62f,3.12f,-1.35f,.18f,2.88f,3.69f);
    plaster(2.8f,3.12f,deck,1.98f,2.88f,.14f);
    for(float h:{3.15f,4.01f,5.85f}){
        wood(2.80f,h,-1.35f,.046f,.085f,3.55f,false);
        wood(2.81f,h,2.15f,1.91f,.085f,.05f,false);
    }
    for(int i=0;i<9;++i)wood(2.81f,3.2f,-1.32f+.43f*i,.045f,.84f,.055f,false);
    plaster(.70f,3.12f,-1.35f,.14f,2.88f,1.46f);
    plaster(.84f,3.12f,-1.35f,.32f,2.88f,.15f);
    plaster(2.24f,3.12f,-1.35f,.38f,2.88f,.15f);
    for(float x:{1.10f,2.20f})wood(x,3.12f,-1.39f,.10f,2.8f,.22f,false);
    wood(1.1f,5.43f,-1.39f,1.20f,.11f,.22f,false);
    plaster(1.16f,5.54f,-1.35f,1.08f,.46f,.15f);
    wood(.68f,5.94f,-1.36f,2.12f,.09f,6.12f,false);
    wood(2.80f,5.94f,deck,1.98f,.09f,2.56f,false);

    auto tile=[](float x,float z,float w,float d,int nx,int nz){
        float dx=w/nx,dz=d/nz;
        add(x,3.121f,z,w,.009f,d,.36f,.43f,.42f,false);
        for(int i=0;i<nx;++i)for(int j=0;j<nz;++j){
            float t=.78f+.022f*((i*7+j*3)%4);
            add(x+i*dx+.005f,3.13f,z+j*dz+.005f,dx-.01f,.014f,dz-.01f,t*.88f,t,t*.97f,false);
        }
    };
    tile(.84f,-1.2f,1.78f,3.54f,5,10);
    tile(.70f,2.34f,4.f,2.34f,11,7);
    // Vanity, inset basin and framed silvered mirror on the left.
    add(.84f,3.14f,-.93f,.34f,.72f,1.08f,.44f,.23f,.11f);
    for(int i=0;i<3;++i){
        add(1.18f,3.18f+.22f*i,-.9f,.022f,.205f,1.02f,.63f,.37f,.18f,false);
        add(1.203f,3.30f+.22f*i,-.51f,.028f,.022f,.25f,.18f,.16f,.13f,false);
    }
    add(.84f,3.86f,-.96f,.39f,.09f,1.15f,.94f,.94f,.86f);
    add(.94f,3.951f,-.72f,.25f,.01f,.64f,.57f,.72f,.70f,false);
    add(.88f,3.95f,-.43f,.044f,.21f,.045f,.42f,.55f,.57f,false);
    add(.88f,4.13f,-.43f,.20f,.035f,.045f,.69f,.77f,.79f,false);
    wood(.84f,4.25f,-.90f,.04f,1.03f,1.f,false);
    add(.88f,4.30f,-.85f,.012f,.93f,.90f,.56f,.77f,.82f,false);
    add(.90f,5.30f,-.84f,.065f,.045f,.88f,1,.89f,.63f,false);

    // Separate the WC from the shower with a low screen, keeping a metre-wide aisle.
    add(1.98f,3.14f,.63f,.56f,.35f,.75f,.85f,.89f,.86f);
    add(1.95f,3.49f,.59f,.62f,.10f,.73f,.99f,.99f,.94f,false);
    add(2.01f,3.49f,1.25f,.50f,.59f,.21f,.90f,.93f,.90f);
    add(2.18f,4.08f,1.32f,.13f,.015f,.06f,.49f,.56f,.55f,false);
    plaster(1.88f,3.12f,1.51f,.74f,1.34f,.11f);
    wood(1.85f,4.46f,1.50f,.78f,.06f,.13f,false);
    for(int i=0;i<6;++i)wood(1.9f+.13f*i,4.52f,1.54f,.036f,1.42f,.045f,false);
    wood(.70f,4.48f,.68f,.15f,.045f,.86f,false);
    for(int i=0;i<2;++i)add(.82f,3.88f,.74f+.37f*i,.05f,.63f,.32f,.41f+.42f*i,.68f+.14f*i,.70f,false);

    // Wet room. A full-size cedar soaking tub sits across the reclaimed bay.
    add(3.22f,3.14f,2.66f,1.22f,.55f,1.82f,.47f,.25f,.115f);
    for(int i=0;i<15;++i)
        add(3.20f,3.18f,2.67f+.12f*i,.023f,.49f,.113f,.65f+.03f*(i%3),.39f,.20f,false);
    for(float x:{3.17f,4.36f})add(x,3.67f,2.61f,.13f,.13f,1.92f,.83f,.57f,.30f);
    for(float z:{2.61f,4.40f})add(3.30f,3.67f,z,1.06f,.13f,.13f,.83f,.57f,.30f);
    add(3.30f,3.69f,2.74f,1.06f,.04f,1.66f,.19f,.59f,.65f,false);
    for(int i=0;i<9;++i)
        add(3.37f+.21f*(i%4),3.731f,2.87f+.16f*i,.10f+.035f*(i%3),.002f,.012f,.49f,.81f,.80f,false);
    add(3.74f,3.75f,2.34f,.18f,.28f,.09f,.33f,.39f,.38f,false);
    add(3.78f,3.99f,2.43f,.10f,.05f,.47f,.64f,.73f,.71f,false);
    // Frosted panes behind the existing exterior lattice.
    add(4.81f,4.02f,1.60f,.035f,1.28f,1.8f,.58f,.76f,.74f,false);
    add(1.60f,4.02f,4.82f,1.8f,1.28f,.035f,.58f,.76f,.74f,false);
    // Rain shower, stone splashback, soap shelf, stool and drain.
    for(int j=0;j<10;++j)for(int i=0;i<6;++i){
        float t=.48f+.04f*((i+3*j)%4);
        add(.70f,3.15f+.25f*j,2.64f+.32f*i,.03f,.241f,.31f,t*.62f,t,t*.97f,false);
    }
    add(.75f,4.05f,3.47f,.05f,1.26f,.05f,.55f,.62f,.65f,false);
    add(.75f,5.28f,3.47f,.71f,.04f,.05f,.76f,.80f,.81f,false);
    add(1.24f,5.22f,3.28f,.42f,.06f,.42f,.40f,.48f,.50f,false);
    add(.73f,4.02f,3.28f,.15f,.09f,.42f,.72f,.77f,.77f,false);
    wood(.73f,4.23f,3.86f,.19f,.055f,.59f,false);
    for(int i=0;i<3;++i){
        add(.78f,4.285f,3.91f+i*.16f,.1f,.18f+.03f*i,.10f,.3f+.28f*i,.76f,.68f-.19f*i,false);
        add(.81f,4.465f+.03f*i,3.94f+i*.16f,.04f,.04f,.04f,.17f,.18f,.15f,false);
    }
    wood(.98f,3.14f,3.95f,.43f,.32f,.42f);
    add(.94f,3.46f,3.91f,.51f,.06f,.50f,.69f,.44f,.24f,false);
    add(1.40f,3.145f,3.33f,.23f,.006f,.23f,.22f,.27f,.26f,false);
    for(int i=0;i<5;++i)add(1.42f+.043f*i,3.152f,3.34f,.016f,.003f,.21f,.65f,.68f,.68f,false);
}
