def capitolo():
    g=G(); yield from g.aspetta(6)
    for n,(x,y,z,yaw,pitch) in enumerate(((900,0,120,0,-6),(2500,0,120,0,-12),(6200,0,120,0,0),(8200,0,120,25,-10))):
        g.e.set_actor_location(V(x,y,z),False,True); g.guarda(yaw,pitch); yield from g.aspetta(1.6); g.foto(f"0{n}_vista"); yield from g.aspetta(.3)
