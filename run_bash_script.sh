#bash script that calculate size of pkg with different amount of threads 
#and records time taken for each thread.

program="./mdu"
testedDirectory="/pkg/"
outputFile="RunTimes.txt"

: > $outputFile
echo "Threads,Time(s)" > $outputFile

for threads in $(seq 1 100); do
    timeResult=$(/usr/bin/time -f "%e" sh -c "$program -j $threads $testedDirectory > /dev/null 2>/dev/null" 2>&1)
    
    echo "$threads,$timeResult" >> $outputFile
done
