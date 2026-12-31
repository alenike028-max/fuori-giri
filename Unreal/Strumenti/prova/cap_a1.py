def capitolo():
    g=G(); yield from g.aspetta(2.5); z=g.pos().z
    for n,(x,y,yaw,p) in enumerate(((-430,-160,20,0),(-330,-300,20,8),(-120,-360,60,16),(-150,170,80,2),(-60,300,90,6),(-400,320,90,-14),(300,-300,150,5))):
        g.e.set_actor_location(V(x,y,z),False,True); g.guarda(yaw,p); yield from g.aspetta(.9); yield from g.scatto(f"0{n}_vista")
    for n,(x,y,px,py,pz) in enumerate(((-98,392,-98,484,176),(-45,392,-45,484,180),(0,375,0,470,160))):
        g.e.set_actor_location(V(x,y,z),False,True); d=V(px-x,py-y,pz-z-68); g.guarda(math.degrees(math.atan2(d.y,d.x)),math.degrees(math.atan2(d.z,math.hypot(d.x,d.y)))); yield from g.aspetta(.7); yield from g.scatto(f"1{n}_invito"); g.cmd("Input.+key E 1"); yield from g.aspetta(.8); g.cmd("Input.-key E"); yield from g.aspetta(1.7); yield from g.scatto(f"1{n}_vicino"); yield from g.aspetta(4.2); yield from g.scatto(f"1{n}_lettura"); yield from g.aspetta(5.5)
