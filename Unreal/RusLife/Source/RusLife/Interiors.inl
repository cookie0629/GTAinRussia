namespace RusStreet
{
inline void Plan::shop()
{
    storefront(8, 26, -14, -27, 16, 0xb28160, "П Р О Д У К Т Ы");
    for (float x : {10.f, 13.f, 22.f, 24.8f})
    {
        box(x, -21, 1.05f, .73f, 6, 2.1f, Wood, true);
        for (int shelf = 0; shelf < 4; shelf++)
        {
            float z = .32f + shelf * .43f;
            box(x, -21, z, 1.2f, 6, .06f, Stone);
            for (int j = 0; j < 15; j++)
            {
                Tint color[] = {0xa74b3d, 0xe3c78c, 0x6a8b77, 0xe5e3cd, 0xa77842};
                for (float dir : {-1.f, 1.f})
                {
                    const float cx = x + dir * .47f, cy = -23.72f + j * .385f;
                    Tint Label = color[(j / 3 + shelf) % 5];
                    if ((shelf + j / 5) % 3 == 0)
                    {
                        post(cx, cy, z + .16f, .175f, .26f, 0x345850);
                        post(cx, cy, z + .31f, .086f, .06f, 0x345850);
                        post(cx, cy, z + .35f, .091f, .028f, Red);
                        post(cx, cy, z + .15f, .18f, .116f, Label);
                    }
                    else
                    {
                        box(cx, cy, z + .18f, .22f, .31f, .27f, Label);
                        box(cx, cy, z + .235f, .225f, .305f, .065f, Cream);
                        box(cx, cy, z + .134f, .226f, .18f, .032f, Metal);
                    }
                }
            }
        }
    }
    box(18, -21, .49f, 3.4f, .68f, .98f, Green, true);
    box(18, -21, 1, 3.55f, .78f, .09f, Cream);
    box(19, -21, 1.28f, .44f, .22f, .37f, Metal);
    box(19, -20.87f, 1.3f, .38f, .05f, .21f, 0x9bc59d);
    sign(19,-20.83f,1.31f,90,.079f,"КАССА  01",Metal);
    box(17,-20.55f,.59f,1.05f,.04f,.41f,Cream);
    sign(17,-20.52f,.59f,90,.102f,"МИР   •   СБП",Green);
    for(float x : {16.66f,17.13f})
    {
        box(x,-21,1.145f,.4f,.47f,.19f,Wood);
        for(int n=0;n<12;++n)
            ball(x-.14f+(n%4)*.093f,-21.12f+(n/4)*.108f,1.26f+.018f*(n%2),
                 .106f,.109f,.102f,x<17?0x9aaf45:0xc65230);
    }
    box(19, -25.8f, 1.2f, 4, .7f, 2.4f, 0xc8d5cf, true);
    for (int i = 0; i < 3; i++)
    {
        const float x=17.7f + i*1.29f;
        box(x,-25.4f,1.3f,1.15f,.09f,1.9f,0x465b62);
        for(int j=0;j<5;j++)
        {
            float z=.38f+j*.366f;
            box(x,-25.26f,z,1.16f,.27f,.034f,0xb7ced0);
            for(int n=0;n<7;n++)
            {
                if((n+7*j+3*i)%13==1)continue;
                const float cx=x-.454f+n*.15f;
                box(cx,-25.25f,z+.152f,.137f,.146f,.267f,0xe1ded6);
                box(cx,-25.25f,z+.12f,.14f,.15f,.102f,j%2?0x51818e:0x759176);
                post(cx,-25.25f,z+.3f,.069f,.032f,0x3972a1);
            }
        }
        box(x-.54f,-25.05f,1.33f,.05f,.06f,.57f,Metal);
    }
    box(19,-25.25f,2.63f,4.05f,.31f,.48f,Green);
    sign(19,-25.06f,2.64f,90,.235f,"МОЛОЧНЫЕ ПРОДУКТЫ");
    box(15.7f,-24.51f,1.88f,1.14f,.08f,1.53f,0x8e3932);
    sign(15.7f,-24.45f,2.34f,90,.137f,"АКЦИЯ");
    sign(15.7f,-24.45f,1.97f,90,.161f,"ХЛЕБ");
    sign(15.7f,-24.45f,1.53f,90,.29f,"69");
    sign(11.7f, -14.16f, 2.7f, -90, .23f, "ВЫХОД");
    box(13, -24.65f, 1.7f, 7, .18f, 3.4f, Stone, true);
    sign(14, -24.54f, 2, 90, .2f, "СКЛАД", Metal);
    for (int i = 0; i < 4; i++)
        box(10 + i, -26, .44f, .86f, .74f, .88f, 0xac854e, true);
}
inline void Plan::cafe()
{
    storefront(13, 30, 15, 29, 20, 0xbfa47c, "В О Л Н А   •   К О Ф Е");
    // Timber floor and dark wainscot frame the small evening stage.
    for(int n=0;n<68;++n)
        box(13.125f+n*.25f,22,.017f,.246f,13.89f,.012f,
            n%5==0 ? 0x775541 : n%3 ? 0x916e50 : 0x876248);
    for(float x : {13.2f,29.8f})
    {
        box(x,22,.63f,.08f,13.7f,1.26f,0x3d5751);
        box(x,22,1.29f,.14f,13.7f,.08f,Wood);
        for(float y : {17.f,21.f,25.f,27.f})
        {
            box(x,y,2.5f,.12f,1.3f,1.72f,Wood);
            box(x,y,2.5f,.15f,1.2f,1.62f,0xede0bf);
            box(x,y,2.63f,.17f,.94f,1.06f,y<22 ? 0xae563c : Green);
            ball(x,y,2.75f,.21f,.5f,.5f,0xedb35a);
            sign(x+(x<20?.14f:-.14f),y,1.91f,x<20?0:180,.093f,"ВОЛНА   09");
        }
    }
    box(21.5f,28.8f,.62f,16.6f,.09f,1.24f,0x3d5751);
    box(21.5f,28.8f,1.28f,16.6f,.14f,.09f,Wood);
    box(24.5f,28.74f,2,6.58f,.18f,3.72f,0x352c30);
    for(int j=0;j<26;j++)
        post(21.4f+j*.248f,28.61f,2,.274f,3.62f,j%2 ? 0x703039 : 0x652332);
    box(24.5f,28.41f,2.6f,4.9f,.08f,1.34f,0x212f32);
    sign(24.5f,28.35f,2.83f,-90,.31f,"В О Л Н А",0xffb660);
    sign(24.5f,28.35f,2.32f,-90,.19f,"ЖИВАЯ МУЗЫКА   /   20:00");
    for(int j=0;j<40;j++)
    {
        float t=j/39.f;
        const float z=3.68f-.73f*std::sin(t*3.14159f);
        box(14+j*.382f,26,z,.4f,.02f,.021f,Metal);
        if(j%2==0)
            ball(14+j*.382f,26,z-.07f,.143f,.143f,.169f,Light);
    }
    for(float x : {22.2f,26.8f})lamps.push_back({x,27.68f,2.92f});
    box(25, 19, .55f, 5, .8f, 1.1f, Wood, true);
    box(25, 19, 1.13f, 5.14f, .9f, .08f, Stone);
    box(26, 19, 1.38f, .72f, .5f, .5f, Metal);
    box(25, 15.24f, 2.1f, 3, .12f, 1.45f, 0x344338);
    sign(25, 15.33f, 2.3f, 90, .17f, "КОФЕ   160 ₽     ЧАЙ   90 ₽");
    for (float y : {19.8f, 25.f})
        for (float x : {15.f, 18.f})
        {
            post(x, y, .38f, .1f, .76f, Metal, true);
            post(x, y, .79f, 1.06f, .12f, Wood);
            for (float dy : {-.83f, .83f})
            {
                post(x,y+dy,.47f,.51f,.086f,0x6c4333);
                for(float sx : {-.155f,.155f})
                    for(float sy : {-.155f,.155f})
                        post(x+sx,y+dy+sy,.25f,.044f,.46f,Metal);
                for(float sx : {-.165f,.165f})
                    post(x+sx,y+dy*1.21f,.72f,.038f,.48f,Metal);
                box(x, y + dy * 1.2f, .89f, .43f, .06f, .21f, Wood);
            }
            post(x, y, .92f, .1f, .21f, Green);
            for(float dx : {-.041f,0.f,.038f})
            {
                post(x+dx,y,1.04f,.009f,.24f,Green);
                ball(x+dx,y,1.12f+dx,.079f,.084f,.077f,dx<0?Red:0xe2a066);
            }
            for(float dx : {-.32f,.32f})
            {
                post(x+dx,y,.86f,.21f,.018f,Cream);
                post(x+dx,y,.916f,.127f,.11f,Cream);
                post(x+dx,y,.972f,.108f,.006f,0x3a2318);
            }
        }
    box(24.5f, 27, .12f, 6, 3.5f, .24f, Wood);
    for (float x : {22.f, 27.f})
    {
        box(x, 27, .8f, .62f, .65f, 1.22f, Metal, true);
        ball(x,26.664f,.69f,.467f,.067f,.467f,0x191e24);
        ball(x,26.664f,1.17f,.26f,.065f,.26f,0x191e24);
    }
    post(24.5f,26.47f,.282f,.52f,.064f,Metal);
    post(24.5f,26.47f,1.076f,.033f,1.57f,Metal);
    ball(24.5f,26.47f,1.86f,.084f,.23f,.081f,0x191e24);
    ball(24.5f,26.57f,1.86f,.092f,.102f,.093f,Stone);
}
inline void Plan::flat()
{
    block(48, -3, 18, 18, 5, 0xcdad7b, 3.4f);
    box(48, -3, .005f, 18, 18, .02f, 0xc09a6d);
    for(int n=0;n<76;n++)
    {
        float y=-11.86f+n*.235f;
        if(y<-6)box(47.3f,y,.021f,5.3f,.231f,.014f,0x8e9991);
        else box(47.3f,y,.021f,5.3f,.231f,.014f,n%3 ? 0x916748 : 0x845c40);
        box(53.5f,y,.021f,6.95f,.231f,.014f,n%5==1 ? 0x986e50 : n%3 ? 0x916748 : 0x845c40);
    }
    for(float y : {-11.84f,5.84f})
        box(50.5f,y,.076f,12.7f,.09f,.15f,Cream);
    for(float x : {49.89f,50.11f,56.78f})
        for(float y : {-9.25f,-.5f})
            box(x,y,.079f,.082f,5.42f,.15f,Cream);
    // Entryway and a small notice from the landlord.
    box(49.84f,-.56f,1.63f,.079f,1.63f,1.46f,Wood);
    box(49.78f,-.56f,1.63f,.05f,1.51f,1.36f,0xd2aa76);
    box(49.74f,-.79f,1.64f,.048f,.67f,.81f,0xefe0bf);
    sign(49.7f,-.79f,1.79f,180,.092f,"КВ.  24",Green);
    sign(49.7f,-.79f,1.56f,180,.071f,"СЕНТЯБРЬ",Metal);
    box(49.74f,-.115f,1.8f,.042f,.46f,.39f,0x457278);
    ball(49.7f,-.15f,1.8f,.055f,.21f,.21f,Light);
    box(49.57f,-.56f,.43f,.66f,2.32f,.84f,0x385951);
    box(49.56f,-.56f,.88f,.71f,2.42f,.082f,Wood);
    for(float y : {-1.29f,-.57f,.15f})
    {
        box(49.22f,y,.45f,.052f,.697f,.72f,0x52726a);
        ball(49.17f,y,.69f,.065f,.069f,.069f,0xd8ae58);
    }
    post(49.48f,.26f,1.065f,.26f,.29f,0xa95233);
    for(int n=0;n<10;n++)
        ball(49.48f+.14f*std::cos(n*2.4f),.26f+.14f*std::sin(n*2.4f),1.29f+.17f*(n%3),
             .185f,.17f,.36f,n%2 ? 0x405c37:0x708350);
    box(45.33f,-3,.035f,1.47f,1.92f,.015f,0x344b45);
    for(int j=0;j<9;j++)
        box(44.69f+j*.157f,-3,.045f,.055f,1.88f,.01f,0x516557);
    box(48, -3, 3.31f, 18, 18, .18f, Cream);
    for (float y : {-12.f, 6.f})
        box(48, y, 1.65f, 18, .25f, 3.3f, Stone, true);
    for (float x : {39.f, 44.f})
    {
        for (float y : {-8.f, 2.f})
            box(x, y, 1.65f, .25f, 8, 3.3f, x == 39 ? Stone : Cream, true);
        box(x, -3, 2.95f, .28f, 2, .7f, Stone);
    }
    box(38.82f,-5.3f,2.27f,.09f,1.97f,.55f,0x214a68);
    sign(38.759f,-5.3f,2.27f,180,.15f,"СЛОБОДСКАЯ   8");
    for(float y : {-4.01f,-1.99f})
        box(38.96f,y,1.32f,.28f,.09f,2.64f,0x284e4d);
    box(38.96f,-3,2.62f,.3f,2.13f,.1f,0x284e4d);
    for(int n=0;n<3;n++)
        for(int j=0;j<4;j++)
            box(38.764f,-4.34f+.048f*n,1.324f+.045f*j,.025f,.031f,.025f,Cream);
    box(38.8f,-1.06f,1.69f,.11f,1.33f,1.13f,Wood);
    box(38.734f,-1.06f,1.69f,.03f,1.22f,1.02f,0xb39a7a);
    sign(38.71f,-1.06f,2.05f,180,.097f,"ОБЪЯВЛЕНИЯ",Metal);
    for(int n=0;n<3;n++)
        box(38.70f,-1.43f+.356f*n,1.66f-.055f*n,.018f,.319f,.458f,n==1?0xe2c478:0xede7cf);
    lamps.push_back({38.41f,-3,2.6f});
    box(38.82f, -4.29f, 1.42f, .1f, .2f, .36f, Metal);
    box(38.5f, -3, 2.87f, 1.5f, 2.8f, .16f, Metal);
    for (int i = 0; i < 8; i++)
        box(41, -6 - i * .31f, .09f * (i + 1), 2, .31f, .18f * (i + 1), Stone, true);
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 3; j++)
            box(43.75f, 1 + i * .43f, 1 + j * .38f, .31f, .4f, .34f, 0x668183);
    box(57, -7, 1.65f, .25f, 10, 3.3f, Cream, true);
    box(57, 3, 1.65f, .25f, 6, 3.3f, Cream, true);
    box(58.1f, -1, 0, 2.6f, 5, .15f, Stone);
    box(59.35f, -1, .55f, .13f, 5, 1.1f, Metal, true);
    for (float y : {1.5f, -3.5f})
        box(58.2f, y, .55f, 2.4f, .13f, 1.1f, Metal, true);
    for (float y : {3.f, -8.f})
    {
        box(56.8f,y,1.85f,.22f,3.6f,1.91f,0x354f64);
        for(int n=0;n<9;++n)
        {
            float h=.58f+(n%5)*.157f, cy=y-1.55f+.386f*n;
            box(56.675f,cy,.9f+h*.5f,.02f,.39f,h,n%2 ? 0x293d4a : 0x223340);
            for(int f=0; f<3; ++f)
                if((n+f)%3)box(56.65f,cy,1.03f+f*.172f,.02f,.109f,.063f,(f+n)%4 ? 0x7c8391 : Light);
        }
        for(float dy : {-1.79f,-.55f,.55f,1.79f})
            box(56.6f,y+dy,1.85f,.115f,.075f,1.98f,0xeee0c6);
        for(float z : {.9f,2.32f,2.83f})
            box(56.61f,y,z,.1f,3.62f,.066f,0xeee0c6);
        box(56.55f,y,.874f,.49f,3.98f,.096f,Cream);
        for(int n=0;n<19;n++)
            box(56.74f,y-1.25f+.139f*n,.47f,.18f,.112f,.613f,0xe0cfae);
        box(56.35f,y,3.03f,.047f,4.65f,.046f,Metal);
        for(float side : {-1.f,1.f})
            for(int n=0;n<6;n++)
                post(56.36f+.037f*(n%2),y+side*(1.64f+n*.111f),1.61f,.169f,2.83f,
                     n%2 ? 0x516662 : 0x475853);
    }
    box(50, -9.25f, 1.65f, .17f, 5.5f, 3.3f, Cream, true);
    box(50, -.5f, 1.65f, .17f, 5, 3.3f, Cream, true);
    box(47.3f, -6, 1.65f, 2.7f, .2f, 3.3f, Cream, true);
    box(45.5f, -10, .48f, 1, 2.6f, .96f, 0xe1ded6, true);
    post(48, -9, .43f, .64f, .85f, 0xeee7db, true);
    box(54, -9.4f, .28f, 2.2f, 3.2f, .56f, Wood, true);
    box(54, -9.4f, .63f, 2.2f, 3.2f, .24f, Cream);
    box(54, -8.93f, .82f, 2.22f, 2.28f, .18f, 0x758b93);
    ball(54, -10.45f, .87f, 1.83f, .75f, .29f, 0xe5ded5);
    box(54,-11.13f,.82f,2.28f,.133f,1.4f,Wood);
    box(54,-8.18f,.96f,2.259f,.582f,.127f,0xbe7950);
    for(float x : {52.33f,55.67f})
    {
        box(x,-10.43f,.33f,.77f,.73f,.66f,Wood);
        box(x,-10.03f,.42f,.69f,.067f,.33f,0x926548);
        ball(x,-9.987f,.42f,.087f,.063f,.081f,0xc49254);
        post(x,-10.43f,.706f,.28f,.077f,Metal);
        post(x,-10.43f,.963f,.042f,.49f,Metal);
        post(x,-10.43f,1.263f,.537f,.392f,Light);
        lamps.push_back({x,-10.43f,1.52f});
    }
    box(53.41f,-6.63f,.037f,3.81f,2.2f,.016f,0x773e36);
    box(53.41f,-6.63f,.05f,3.54f,1.97f,.012f,0xc49b66);
    box(53.41f,-6.63f,.062f,3.36f,1.8f,.012f,0x803d35);
    for(int n=0;n<5;++n)
    {
        box(52.17f+n*.62f,-6.63f,.076f,.42f,.42f,.015f,0xbe9162,false,45);
        box(52.17f+n*.62f,-6.63f,.088f,.261f,.261f,.015f,0x394d4f,false,45);
    }
    box(52, 3.8f, 1.08f, 2, .7f, 2.16f, Wood, true);
    box(47, 5.4f, .5f, 4, 1, 1, Green, true);
    box(47, 5.4f, 1.04f, 4.1f, 1.04f, .09f, Cream);
    box(49.6f, 5.4f, 1, .9f, 1, 2, 0xe8e5da, true);
    post(47, 5, 1.19f, .33f, .26f, Metal);
    box(55, 1.4f, .37f, 1.14f, 3.1f, .74f, 0x8f6450, true);
    box(55.6f, 1.4f, .85f, .27f, 3.12f, 1, 0x8f6450, true);
    for (float x : {41.f, 47.f, 53.f})
        for (float y : {-8.f, 1.f})
        {
            lamps.push_back({x, y, 2.73f});
            ball(x, y, 2.98f, .5f, .5f, .28f, Light);
        }
}
} // namespace RusStreet
