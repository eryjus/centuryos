# TODO


## Some important commands

make; for i in {1..10}; do timeout 10s make run > `date +%Y%m%d%H%M%S`.log; done
for file in *.log; do util/check.sh $file; done


