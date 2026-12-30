RZ=float(sys.argv[9]);dim=1.3 if name=='navi' else 1.35
area((-3,-9,3),(0,-2,-3.5),12,3,480,(1,.94,.87));area((-12,4,12),(-3,11,2),3,3,1700,(1,.87,.70));area((12,3,9),(7,10,2),3,3,700,(1,.9,.78))
area((-5,-11,7),(0,0,1.5),6,4,300,(1,.96,.92))
area((3,12.2,4),(1,2,2),9,7,420,(1,.80,.55));area((-9,5,13),(-6,12,3),4,4,900,(1,.86,.68));area((10,5,13),(8,12,3),4,4,700,(1,.86,.68))
for o in [o for o in sc.collection.objects if o.type=='LIGHT' and o.data.type=='AREA'][-4:]:o.visible_glossy=False;o.visible_transmission=False
area((0,-13,-1.5),(0,-3.4,-2.4),16,2.5,520,(1,.93,.84))   # on the gear under the desk
area((-14,5,7),(-12,12,3),3,8,420,(1,.86,.7));area((14,5,7),(12,12,3),3,8,420,(1,.86,.7))   # along the black panels
