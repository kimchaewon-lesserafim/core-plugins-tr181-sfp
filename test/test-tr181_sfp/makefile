include ../test_defines.mk

TARGET = $(OBJDIR)/test-tr181-sfp
TEST_UTILS_SRC_DIR = ../test_utils
TEST_UTILS_SOURCES = $(wildcard $(TEST_UTILS_SRC_DIR)/*.c)

$(info $(TARGET))
SOURCES += $(TEST_UTILS_SOURCES) $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o))) 

include ../test_targets.mk

