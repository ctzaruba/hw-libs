#! bin/bash
# test_script.sh
# Script look into a folder and test if there is file main.cpp or not 

#
#myarray=(`find * -maxdepth 1 -name "main.cpp"`)
#myarray={"Ahoj, Zdar, Cus"}



function printHeader(){
echo "" >> _logs_/BUILD_FAILED.log 
echo "-----------------------------------------------" >> _logs_/BUILD_FAILED.log 
printf "PROJECT %s BUILD LOG \n" "$1" >> _logs_/BUILD_FAILED.log
echo "-----------------------------------------------" >> _logs_/BUILD_FAILED.log
echo "" >> _logs_/BUILD_FAILED.log 
}


#Get all directories in hw_libs_ file
myarray=(`ls -d */`)

# Text Colors 

RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# bootloader keyword
substring="bootloader"

if [ -d "_logs_" ];
	then
		echo "_logs_ directory already initialized"
	else
		mkdir _logs_
fi		

echo "ERROR LOG " > _logs_/BUILD_FAILED.log 

# iterate over all directiories 

FAIL_COUNTER=0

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
					node _makescript_.js ${i:0:${#i}-1} BYZANCE_IODAG3E_BOOTLOADER &>_logs_/${i:0:${#i}-1}.log
					if [ $? == 0 ]; then
						printf "\r%s\t\t${GREEN}%s${NC} \n" "Testing file $i....Building" "BUILD SUCCEEDED (BOOTLOADER)"
					else 
						let "FAIL_COUNTER++"
						printf "\r%s\t\t${RED}%s${NC} \n" "Testing file $i....Building" "BUILD FAILED (BOOTLOADER)"
					fi	
					
			else
				
					#BOOT AS MAIN FIRMWARE
					node _makescript_.js ${i:0:${#i}-1} BYZANCE_IODAG3E &>_logs_/${i:0:${#i}-1}.log
					
					if [ $? == 0 ]; then
						printf "\r%s\t\t${GREEN}%s${NC} \n" "Testing file $i....Building" "BUILD SUCCEEDED"
					else 
						let "FAIL_COUNTER++"
						printf "\r%s\t\t${RED}%s${NC} \n" "Testing file $i....Building" "BUILD FAILED"
						
						printHeader ${i:0:${#i}-1}
						cat _logs_/${i:0:${#i}-1}.log >> _logs_/BUILD_FAILED.log 
					fi		
					
			fi
			
			
			
			
		else
			#printf "%s" "Testing file $i...."
			printf "\r%s\t\t${YELLOW}%s${NC} \n" "Testing file $i...." "DOESN'T HAVE main.cpp";
	fi
done

echo "TEST DONE"
printf "Number of failed builds %s \n" "$FAIL_COUNTER"
exit $FAIL_COUNTER
#node _makescript_.js byzance BYZANCE_YODAG3E 

#TMP="byzance/"
#echo ${TMP:0:${#TMP}-1}
 



