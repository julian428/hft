BITSTREAM ?= build/hft_top.bit
SV_FILES  := $(shell find hw/rtl hw/tb -type f \( -name '*.sv' -o -name '*.svh' \) 2>/dev/null | sort)

.PHONY: vivado-gui bitstream flash fmt fmt-check clean

vivado-gui:
	vivado -source scripts/create_project.tcl > /dev/null &

bitstream:
	vivado -mode batch -source scripts/build_bitstream.tcl

flash:
	openFPGALoader -c digilent_hs3 $(BITSTREAM)

fmt:
	verible-verilog-format --flagfile=.verible-format --inplace $(SV_FILES)

fmt-check:
	@status=0; \
	for f in $(SV_FILES); do \
		verible-verilog-format --flagfile=.verible-format "$$f" | diff -u "$$f" - >/dev/null || { echo "Requires formatting: $$f"; status=1; }; \
	done; \
	exit $$status

clean:
	rm -rf vivado_work build *.bit *.jou *.log *.str *.pb *.wdb *.dcp .Xil xsim.dir clockInfo.txt vivado_featurestore.json webtalk* usage_statistics_webtalk.*
