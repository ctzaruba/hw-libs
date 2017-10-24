#! bin/bash
# test_script.sh
# Script look into a folder and test if there is file main.cpp or not 

#
#myarray=(`find * -maxdepth 1 -name "main.cpp"`)
#myarray={"Ahoj, Zdar, Cus"}

#Get all directories in hw_libs_ file
myarray=(`ls -d */`)

# Text Colors 

RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# bootloader keyword
substring="_bootloader"

# iterate over all directiories 

for i in ${myarray[@]}; do
	printf "%s" "Testing file $i...."
	if [ -a $i"main.cpp" ];
		then
		
			printf "%s" "Building"
			
			# Test if the keyword is in the directory name
			BOOTLOADER="FALSE"
			
			if test "${i#*$substring}" != "$i" 
			then
				BOOTLOADER="TRUE"
			fi
				
			
			if [ $BOOTLOADER == "TRUE" ]; then
					
					#BOOT AS BOOTLOADER 
					node _makescript_.js ${i:0:${#i}-1} BYZANCE_IODAG3E_BOOTLOADER &>/dev/null
					if [ $? == 0 ]; then
						printf "\r%s\t\t${GREEN}%s${NC} \n" "Testing file $i....Building" "BUILD SUCCEEDED (BOOTLOADER)"
					else 
						printf "\r%s\t\t${RED}%s${NC} \n" "Testing file $i....Building" "BUILD FAILED (BOOTLOADER)"
					fi	
					
			else
				
					#BOOT AS MAIN FIRMWARE
					node _makescript_.js ${i:0:${#i}-1} BYZANCE_IODAG3E &>/dev/null #_logs_/${i:0:${#i}-1}.log
					
					if [ $? == 0 ]; then
						printf "\r%s\t\t${GREEN}%s${NC} \n" "Testing file $i....Building" "BUILD SUCCEEDED"
					else 
						printf "\r%s\t\t${RED}%s${NC} \n" "Testing file $i....Building" "BUILD FAILED"
					fi		
					
			fi
			
			
			
			
		else
			#printf "%s" "Testing file $i...."
			printf "\r%s\t\t${YELLOW}%s${NC} \n" "Testing file $i...." "DOESN'T HAVE main.cpp";
	fi
done


echo "BUILD BYZANCE"
#node _makescript_.js byzance BYZANCE_IODAG3E 

#TMP="byzance/"
#echo ${TMP:0:${#TMP}-1}
 



