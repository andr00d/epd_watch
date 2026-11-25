.PHONY: watch_build watch_clean watch_flash sim_build sim_clean sim_run help

WATCH_BOARD = 
SIM_BOARD = watch_sim
WATCH_BUILD_DIR = build
SIM_BUILD_DIR = build_sim

help:
	@echo "watch build targets:"
	@echo "  make watch_build"
	@echo "  make watch_clean"
	@echo "  make watch_flash"
	@echo " "
	@echo "  make sim_build"
	@echo "  make sim_clean"
	@echo "  make sim_run"


watch_build:
	west build -b "EPD_watch_V2_4/nrf52832" -d "$(WATCH_BUILD_DIR)" -- -DBUILD_TYPE=watch -DBOARD_ROOT=$(CURDIR)

watch_clean:
	rm -r $(WATCH_BUILD_DIR)

watch_flash:
	pyocd load $(WATCH_BUILD_DIR)/code/zephyr/zephyr.elf --target nrf52832
	@echo " "
	@echo "================================="
	@echo " "
	pyocd rtt -t nrf52832


sim_build:
	west build -b "native_sim/native/64" -d "$(SIM_BUILD_DIR)" -- -DBUILD_TYPE=sim -DBOARD_ROOT=$(CURDIR)

sim_clean:
	rm -r $(SIM_BUILD_DIR)

sim_run:
	$(SIM_BUILD_DIR)/code/zephyr/zephyr.exe
