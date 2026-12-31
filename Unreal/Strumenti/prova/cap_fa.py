def capitolo():
    g=G(); log("mappa",g.mappa)
    for k in range(32//2):
        yield from g.aspetta(2.0); g.foto(f"{k:02d}")
