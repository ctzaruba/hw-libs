#!/bin/bash
# copy_logs.sh
# Copy logs from raspberry pi to my computer 


if ! [ -d "uptime_logs" ]; then
	mkdir uptime_logs
fi	

scp pi@192.168.67.111:/home/pi/IODA_LOGS/* uptime_logs/



