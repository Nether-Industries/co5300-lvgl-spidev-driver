
BUILD := build
TARGET := display_test

.PHONY: firmware
firmware: $(BUILD) $(TARGET)

.PHONY: debug
debug: $(BUILD) $(TARGET)-debug

.PHONY: $(BUILD)
$(BUILD):
	cmake -S . -B $(BUILD)

.PHONY: $(TARGET)
$(TARGET):
	cmake --build $(BUILD) --target $(TARGET) -j 4

.PHONY: $(TARGET)-debug
$(TARGET)-debug:
	cmake --build $(BUILD) --target $(TARGET)

.PHONY: clean
clean:
	rm -rf build

# $(BUILD):
# 	mkdir -p $(BUILD)
