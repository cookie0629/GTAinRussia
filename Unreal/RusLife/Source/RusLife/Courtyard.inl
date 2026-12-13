namespace RusStreet
{
inline void Plan::avenue()
{
    box(0, 0, -.175f, 400, 400, .3f, 0x928c7f);
    box(-27, 0, -.015f, 18, 400, .03f, 0x444d57);
    for (float x : {-36.12f, -17.88f})
        box(x, 0, .032f, .23f, 400, .09f, Stone);
    for (int i = -195; i < 200; i += 6)
        for (float x : {-30.1f, -23.9f})
            box(x, i, .008f, .09f, 2.8f, .014f, Cream);
    for (float x : {-29.6f, -28.08f, -25.92f, -24.4f})
    {
        box(x, 0, .016f, .072f, 400, .032f, 0x999f9e);
        box(x, 0, 5.45f, .026f, 400, .026f, Metal);
    }
    for (int i = -197; i < 200; i += 25)
    {
        post(-17, i, 2.99f, .13f, 6, Metal, true);
        box(-23.5f, i, 5.75f, 13, .08f, .08f, Metal);
        lamp(-38, i + 3.f);
        lamp(-14, i + 7.f);
    }
    for (float y : {0.f, 127.f, -101.f})
        for (int j = 0; j < 15; j++)
            box(-35.35f + j * 1.19f, y, .024f, .69f, 4, .018f, j % 2 ? 0xe8b744 : 0xe6e6da);
    for (float y : {12.f, 130.f})
    {
        box(-14.7f, y, 1.25f, .17f, 5, 2.5f, Glass, true);
        box(-15.9f, y, 2.64f, 2.75f, 5.6f, .22f, Metal);
        box(-14.83f,y,2.29f,.14f,5.04f,.48f,0x245578);
        sign(-14.92f, y, 2.29f, 180, .29f, y<100 ? "37   •   СЛОБОДСКАЯ" : "37   •   ПАРК");
        for(float dy : {-2.46f,-.8f,.8f,2.46f})
            post(-14.88f,y+dy,1.3f,.096f,2.6f,Metal);
        for(float dy : {-2.46f,2.46f})
            post(-16.82f,y+dy,1.3f,.089f,2.6f,Metal);
        box(-14.96f,y-1.6f,1.34f,.052f,1.23f,1.22f,Cream);
        for(int j=0;j<5;j++)
        {
            const float z=1.79f-.19f*j;
            box(-15.f,y-1.6f,z,.04f,1.02f,.037f,j ? Metal : Red);
            ball(-15.03f,y-2.11f,z,.043f,.085f,.085f,Red);
        }
        box(-14.96f,y+1.62f,1.22f,.053f,1.37f,1.55f,0x95342c);
        ball(-15.f,y+1.62f,1.55f,.048f,.61f,.61f,Light);
        sign(-15.02f,y+1.62f,1.01f,180,.21f,"ВОЛНА");
        sign(-15.02f,y+1.62f,.74f,180,.14f,"СБ   20:00");
        for(float dy : {-.58f,.58f})
            box(-15.24f,y+dy,.24f,.49f,.078f,.48f,Metal);
        for(int j=0;j<4;j++)box(-15.04f-j*.118f,y,.501f,.104f,1.69f,.063f,Wood);
        post(-17.1f, y + 3, 1.63f, .09f, 3.26f, Metal);
        box(-17.1f, y + 3, 3, .15f, .95f, .77f, 0x3972a1);
        sign(-17.2f, y + 3, 3, 180, .27f, "Т");
    }
    for (float x : {-36.9f, -17.2f})
    {
        post(x, -2.8f, 1.43f, .12f, 2.86f, Metal, true);
        box(x, -2.8f, 2.4f, .36f, .39f, 1.1f, Metal);
        for (int i = 0; i < 3; i++)
            ball(x, -2.58f, 2.72f - .32f * i, .23f, .1f, .23f, i ? 0x324341 : Red);
    }
    block(-62, 0, 16, 31, 4, 0xa99077);
    box(-52, 0, 3.7f, 5.8f, 10, .37f, Stone);
    for (float y : {-4.7f, 4.7f})
        box(-51.6f, y, 1.75f, 5, .38f, 3.5f, Stone, true);
    sign(-49.02f, 0, 3.77f, 0, .39f, "МЕТРО   СЛОБОДСКАЯ", Metal);
    sign(-49.4f, 0, 5, 0, 1.8f, "М", Red);
    for (float y : {-3.f, 3.f})
    {
        box(-49.7f, y, .91f, .77f, 1.3f, 1.82f, Red, true);
        box(-49.27f, y, 1.2f, .13f, .83f, .6f, Metal);
    }
    block(0, -14.4f, 11, 22.8f, 5, 0xc9a478);
    block(0, 14.4f, 11, 22.8f, 5, 0xc9a478);
    block(0, 0, 11, 6, 4, 0xc9a478, 4.7f);
    for (int i = 0; i < 30; i++)
    {
        float y = -2.9f + i * .2f, h = 1.65f * (1 - std::sqrt(1 - y * y / 9));
        box(0, y, 4.7f - h * .5f, 11.4f, .21f, h + .08f, Cream);
    }
    sign(-5.65f, -4.08f, 2.4f, 180, .26f, "ВО ДВОР", Metal);
    // The arch, drainpipes and storefronts frame the passage seen from the crossing.
    for(float side : {-1.f,1.f})
    {
        box(-5.63f,side*3.16f,1.61f,.48f,.35f,3.24f,Cream);
        for(float z : {.27f,3.18f})
            box(-5.69f,side*3.19f,z,.58f,.51f,.29f,Stone);
        for(float dy : {6.26f,15.97f,25.3f})
        {
            post(-5.81f,side*dy,8.4f,.158f,16.28f,0x605856);
            for(int j=0;j<8;j++)
                post(-5.81f,side*dy,.52f+2.22f*j,.192f,.08f,Metal);
        }
        for(int j=0;j<7;j++)
        {
            float y=side*(4.63f+3.257f*j);
            for(int f=1;f<=4;f++)
            {
                const float z=1.85f+3.3f*f;
                for(float edge : {-.815f,.815f})
                    box(-5.625f,y+edge,z,.16f,.106f,2.1f,Cream);
                box(-5.632f,y,z+1.029f,.24f,1.88f,.17f,Cream);
                if(f==1 || f==3)box(-5.693f,y,z+1.16f,.36f,2.05f,.097f,Stone);
            }
        }
    }
    box(-5.81f,0,5.01f,.48f,6.6f,.29f,Cream);
    box(-5.82f,0,4.73f,.62f,.49f,.75f,Stone);
    box(-5.79f,-7.8f,2.f,.43f,5.94f,3.95f,0x62352d);
    box(-5.79f,7.8f,2.f,.43f,5.94f,3.95f,Green);
    sign(-6.05f, 7.8f, 3.4f, 180, .51f, "АПТЕКА   +");
    sign(-6.05f,-7.8f,3.4f,180,.45f,"К Н И Г И");
    for(float side : {-1.f,1.f})
    {
        box(-6.21f,side*7.8f,2.89f,.96f,6.12f,.091f,Metal);
        for(int i=0;i<5;i++)
        {
            float y=side*(5.56f+1.12f*i);
            box(-6.04f,y,1.55f,.095f,1.03f,2.41f,0x2c414b);
            box(-6.1f,y,2.49f,.032f,1.01f,.33f,0x9b937d);
            if(i==2)
            {
                box(-6.093f,y,.263f,.06f,1.03f,.51f,Metal);
                box(-6.15f,y+.33f,1.18f,.062f,.048f,.49f,Cream);
                continue;
            }
            for(int row=0;row<2;row++)
            {
                float z=.73f+.631f*row;
                box(-6.131f,y,z,.117f,1.03f,.052f,Stone);
                for(int k=0;k<4;k++)
                    box(-6.112f,y-.367f+k*.243f,z+.225f,.071f,.189f,
                        .294f+.066f*((i+k)%3),(k+row+i)%3==0?0x964637:k%2?0xc4b185:0x739286);
            }
        }
    }
    box(-11, -12, 1.35f, 3, 4, 2.7f, Green, true);
    box(-11, -12, 2.8f, 3.6f, 4.5f, .3f, Metal);
    sign(-11, -9.91f, 2.24f, 90, .31f, "ПРЕССА");
    box(-12.56f,-12,1.48f,.102f,3.69f,1.71f,0x28353b);
    box(-12.57f,-12,2.44f,.15f,4.17f,.51f,Green);
    sign(-12.66f,-12,2.45f,180,.326f,"ГАЗЕТЫ");
    box(-12.68f,-12,.85f,.434f,3.94f,.083f,Metal);
    for(int col=0;col<7;col++)
        for(int row=0;row<2;row++)
        {
            if(row && col>3)continue;
            const float y=-13.51f+col*.5f,z=1.21f+row*.62f;
            box(-12.64f,y,z,.069f,.44f,.56f,Cream);
            box(-12.68f,y,z+.184f,.028f,.412f,.104f,col%2?Red:Green);
            box(-12.68f,y,z-.041f,.028f,.311f,.229f,(col+row)%3?0x758790:0xa77347);
            box(-12.68f,y,z-.21f,.028f,.355f,.032f,Metal);
        }
    for (int i = -5; i <= 5; i++)
    {
        if (i == 0)
            continue;
        float y = i * 36.f;
        block(-56, y, 19, 31, 4 + std::abs(i) % 4, i % 2 ? 0xb38565 : 0xd5c6a9);
        if (std::abs(i) > 1)
            block(1, y, 16, 33, 5 + (i % 2), i % 2 ? 0xba8c7c : 0xc8c3b0);
    }
    for (int i = -3; i <= 3; i++)
        for (float x : {-119.f, 97.f, 159.f})
            block(x, i * 55.f, 38, 40, 6 + std::abs(i), 0xb9ae9d);
    for (int i = -3; i <= 3; i++)
        if (i != 0)
            block(35, i * 53.f, 35, 22, 4 + std::abs(i), 0xb49b84);
}
inline Plan::Plan()
{
    avenue();
    shop();
    cafe();
    flat();
    for (float x : {12.f, 31.f})
        for (float y : {-9.f, 10.f})
        {
            tree(x, y, 1.15f, 0x8f913f);
            lamp(x + 2, y);
        }
    bench(30, 9);
    bench(24, -9);
    bench(8, 10);
    for (int i = 0; i < 58; i++)
    {
        float y = -187 + i * 6.55f;
        if (std::abs(y) < 6)
            continue;
        // Keep the pharmacy sign visible and leave the kiosk roof clear.
        if(i%2==0 && std::abs(y)<16) y=y>0 ? 17.f : -17.f;
        tree(i % 2 ? -41 : -10, y, 1 + random() * .55f, i % 3 ? 0x858b45 : 0xb56c2f);
    }
    for (int i = 0; i < 65; i++)
        tree(65 + random() * 80, random() * 300 - 150, 1 + random(), 0x737f42);
    for (int i = 0; i < 16; i++)
    {
        float y = i * 12 - 92.f;
        if (std::abs(y) > 7)
            box(-44, y, .035f, 2.6f, 5.8f, .035f, 0x77836a);
    }
    for (float x : {28.f, 34.f})
        post(x, -9, 1.11f, .115f, 2.22f, Green, true);
    box(31, -9, 2.26f, 6.3f, .15f, .15f, Red);
    for (float x : {30.f, 32.f})
    {
        box(x, -9, .61f, .72f, .43f, .1f, Red);
        for (float dir : {-.3f, .3f})
            post(x + dir, -9, 1.44f, .03f, 1.64f, Metal);
    }
    for (float v : {-200.f, 200.f})
    {
        box(v, 0, 1, .4f, 400, 2, Stone, true);
        box(0, v, 1, 400, .4f, 2, Stone, true);
    }
}
} // namespace RusStreet
