def capitolo():
    g=G(); log("mappa",g.mappa)
    for k in range(46//2):
        yield from g.aspetta(2.0); g.foto(f"{k:02d}")
