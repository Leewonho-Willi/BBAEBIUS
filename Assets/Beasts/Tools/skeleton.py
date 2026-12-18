def data_for(kind):
    bear=kind=='Bear'
    scale=1 if bear else .89
    bones={}
    def put(name,parent,a,b):
        bones[name]=(parent,tuple(round(i*scale,3) for i in a),tuple(round(i*scale,3) for i in b))
    put('root',None,(0,0,0),(0,0,15))
    if bear:
        ctr=[(-55,0,97),(-28,0,95),(19,0,97),(56,0,110),(92,0,110),(129,0,103)]
        put('jaw','head',(101,0,99),(125,0,91))
    else:
        ctr=[(-59,0,105),(-30,0,101),(26,0,102),(69,0,112),(99,0,137),(133,0,125)]
        put('jaw','head',(108,0,118),(130,0,108))
    for i,q in enumerate(['pelvis','spine','chest','neck','head']):
        put(q,['root','pelvis','spine','chest','neck'][i],ctr[i],ctr[i+1])
    if not bear:
        tail=[(-75,0,113),(-94,-1,109),(-109,-1,94),(-119,-3,73),(-129,-8,53),(-142,-13,42),(-156,-17,37)]
        for i in range(6):put('tail_'+str(i+1),'pelvis' if i==0 else 'tail_'+str(i),tail[i],tail[i+1])
    for side,sign in (('L',1),('R',-1)):
        if bear:
            front=[(32,22,116),(53,30,87),(39,32,56),(47,30,19),(52,30,7),(71,30,7)]
            rear=[(-58,23,96),(-43,27,62),(-61,27,29),(-56,28,7),(-37,28,7)]
            ear=[(93,20,122),(89,24,134)]
        else:
            front=[(48,16,121),(71,18,90),(57,17,63),(64,15,21),(66,14,7),(82,14,7)] if sign>0 else [(46,16,121),(67,18,90),(52,17,63),(60,15,21),(60,14,7),(75,14,7)]
            rear=[(-59,18,105),(-46,18,68),(-72,16,35),(-64,20,7),(-48,21,7)] if sign>0 else [(-60,18,105),(-54,18,68),(-87,18,35),(-84,20,7),(-68,21,7)]
            ear=[(108,22,148),(111,26,158)]
        for group,pts,parent in [(['scapula','arm','forearm','hand','frontpaw'],front,'chest'),(['thigh','shin','foot','backpaw'],rear,'pelvis'),(['ear'],ear,'head')]:
            def mirror(p):return (p[0],p[1]*sign,p[2])
            for i,n in enumerate(group):
                name=n+'_'+side
                put(name,parent,mirror(pts[i]),mirror(pts[i+1]))
                parent=name
    bones={n:bones[n] for n in ['root','pelvis','spine','chest','neck','head','jaw']+list(bones)[7:]}
    return {'species':kind,'bones':bones,'scale':scale}
