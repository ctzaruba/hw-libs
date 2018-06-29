#!/bin/bash
#Start log from uptime panel 

COUNTER=0
DEV=true


while [ "$DEV" = true ]; do

  FILE="/dev/ttyACM"$COUNTER
  echo $FILE
  if [ -e $FILE ] ; then
    DATE=$(date +"%F_%H_%M")
    IODA="IODA"$COUNTER"_"$DATE".txt"
    echo $IODA
    let COUNTER=$COUNTER+1
    grabserial -d $FILE -T -b 115200 >~/IODA_LOGS/$IODA&
  else
    DEV=false;
  fi
done



#OUTPUT_IODA_1=$(date +"%F_%H_%M")
#OUTPUT_IODA_1="IODA1_"$OUTPUT_IODA_1".txt"
#echo $OUTPUT_IODA_1

#OUTPUT_IODA_2=$(date +"%F_%H_%M")
#OUTPUT_IODA_2="IODA2_"$OUTPUT_IODA_2".txt"
#echo $OUTPUT_IODA_2 

#grabserial -d /dev/ttyACM0 -T -b 115200 >~/IODA_LOGS/$OUTPUT_IODA_1&
#grabserial -d /dev/ttyACM1 -T -b 115200 >~/IODA_LOGS/$OUTPUT_IODA_2&


