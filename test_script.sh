#! bin/bash
# test_script.sh
# Script look into a folder and test if there is file main.cpp or not 

#
#myarray=(`find * -maxdepth 1 -name "main.cpp"`)
#myarray={"Ahoj, Zdar, Cus"}

#Get all directories in hw_libs_ file
myarray=(`ls -d */`)

#if [ -a byzance/main.cpp ];
#	then
#		echo "TRUE";
#	else
#		echo "NOT TRUE";
#fi

 update_bar(){ 
   list of commands
}

# Text Colors 

RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

# iterate over all directiories 

for i in ${myarray[@]}; do
	printf "%s" "Testing file $i...."
	if [ -a $i"main.cpp" ];
		then
			#echo ${i:0:${#i}-1} "HAS main.cpp";
			#printf "%s" "Testing file $i...."
			printf "%s" "Building"
			node _makescript_.js ${i:0:${#i}-1} BYZANCE_YODAG3E &>/dev/null
			if [ $? == 0 ]; then
				printf "\r%s\t\t${GREEN}%s${NC} \n" "Testing file $i....Building" "BUILD SUCCEEDED"
			else 
				printf "\r%s\t\t${RED}%s${NC} \n" "Testing file $i....Building" "BUILD FAILED"
			fi
			
		else
			#printf "%s" "Testing file $i...."
			printf "\r%s\t\t${YELLOW}%s${NC} \n" "Testing file $i...." "DO NOT HAVE main.cpp";
	fi
done


echo "BUILD BYZANCE"
#node _makescript_.js byzance BYZANCE_YODAG3E 

#TMP="byzance/"
#echo ${TMP:0:${#TMP}-1}
 



