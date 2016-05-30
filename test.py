import ads
import time

addr =  [192, 168, 100, 49, 1, 1]   # simu
# addr =  [192, 168, 100, 109, 1, 1]     # davy
addr =  [5, 37, 125, 124, 1, 1]     # Beckhoff
port = 851

ads.status(addr, port)

res = ads.test(addr, port, "GreenVaribles.A1_Control.SystemTime.Outputs.CurrentTime.wSecond")

print "\n-------------------------------------\nPersistent Variables"
for var in res:
    if var.isPersistent():
        value = var.value()
        if not (var.value() in [68.0, 69.0]):
            print var.name(), '\t' , var.comment(), '\t', var.type(), '\t', value
# res = ads.test(addr, port, "GreenVaribles.ToGombocPortSlider")
# res = ads.test(addr, port, "GreenVaribles.ToGombocStbdSlider")

# t0 = time.time()
# for i in range(2):
#     res = ads.test(addr, port)
# #     print res
#     print time.time() - t0
#     time.sleep(0.5)
# print "variablesDeclaration :"
# res = ads.variablesDeclaration(addr, port)


