RZ=float(sys.argv[9]);dim=1.3 if name=='navi' else 1.35
area((-3,-9,3),(0,-2,-3.5),12,3,480,(1,.94,.87));area((-12,4,12),(-3,11,2),3,3,1700,(1,.87,.70));area((12,3,9),(7,10,2),3,3,700,(1,.9,.78))
area((-5,-11,7),(0,0,1.5),6,4,300,(1,.96,.92))
area((3,12.2,4),(1,2,2),9,7,420,(.93,1,.95));area((-9,5,13),(-6,12,3),4,4,900,(1,.97,.92));area((10,5,13),(8,12,3),4,4,700,(1,.97,.92))
for o in [o for o in sc.collection.objects if o.type=='LIGHT' and o.data.type=='AREA'][-4:]:o.visible_glossy=False;o.visible_transmission=False
