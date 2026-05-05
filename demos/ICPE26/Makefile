SIM=../../src/dag_queues

all: Res/base_cdf.txt Res/finetuned_cdf.txt Res/over_cdf.txt Res/fail_cdf.txt Res/fail_resend_cdf.txt Res/fail_critical_cdf.txt Res/multiple_cdf.txt Res/multiple_finetuned_cdf.txt

Res/base.txt:      Configs/example.dot
Res/finetuned.txt: Configs/example_improved.dot
Res/over.txt:      Configs/example_overallocated.dot

Res/fail.txt:          Configs/example_failures.dot
Res/fail_resend.txt:   Configs/example_failures_resend.dot
Res/fail_critical.txt: Configs/example_failures_critical.dot

Res/multiple.txt:           Configs/example_multiple_flows.dot
Res/multiple_finetuned.txt: Configs/example_multiple_flows_improved.dot

Res/base.trc:      Configs/example.dot
Res/finetuned.trc: Configs/example_improved.dot
Res/over.trc:      Configs/example_overallocated.dot

Res/fail.trc:          Configs/example_failures.dot
Res/fail_resend.trc:   Configs/example_failures_resend.dot
Res/fail_critical.trc: Configs/example_failures_critical.dot

Res/multiple.trc:           Configs/example_multiple_flows.dot
Res/multiple_finetuned.trc: Configs/example_multiple_flows_improved.dot

Res/base.eps: Res/base_cdf.txt Res/over_cdf.txt Res/finetuned_cdf.txt
	gnuplot -c plot_base.gp $(shell grep "#Sink / Source:" Res/base.txt | cut -d '=' -f 2) $(shell grep "#Sink / Source:" Res/finetuned.txt | cut -d '=' -f 2) $(shell grep "#Sink / Source:" Res/over.txt | cut -d '=' -f 2)
Res/fail.eps: Res/fail_cdf.txt Res/fail_resend_cdf.txt Res/fail_critical_cdf.txt
	gnuplot -c plot_failure.gp $(shell grep "#Sink / Source:" Res/fail.txt  | cut -d '=' -f 2) $(shell grep "#Sink / Source:" Res/fail_resend.txt  | cut -d '=' -f 2) $(shell grep "#Sink / Source:" Res/fail_critical.txt | cut -d '=' -f 2)

Res:
	mkdir Res

Res/%.txt: $(SIM) | Res
	@echo Simulating $(filter-out $(SIM), $^)
	$(SIM) -r -s 1 -l 600000 $(filter-out $(SIM), $^) > $@
	@echo "Response times CDF:"
	@grep -v '#' $@
	@echo -n "Received packets: "
	@grep "#Sink / Source:" $@ | cut -d= -f2

Res/%.trc: $(SIM) | Res
	@echo Simulating $(filter-out $(SIM), $^)
	$(SIM) -r -s 1 -l 60000 $(filter-out $(SIM), $^) > /dev/null -t $@

Res/%_cdf.txt: Res/%.txt
	grep -v '#' $< > $@

$(SIM): ../../src/Makefile
	make -C ../../src -j8 release
