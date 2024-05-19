#!/bin/bash                                                                     
cp -a ./Debug/VEHPLATE_GZ_BHH ./vehPlateOpt
cp -a ./Config.ini ./vehPlateOpt
cp -r ./ArtcLib ./vehPlateOpt

#cp -a vehPlateOpt ~
#scp -r vehPlateOpt/ root@192.168.1.55:/opt
scp -r vehPlateOpt/VEHPLATE_GZ_BHH root@192.168.1.55:/opt/vehPlateOpt
#./VEHTYPE_HB

