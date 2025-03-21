INCDIR = $(realpath ../mock_includes)
MOCK_SRCDIR = $(realpath ../mock_src)

include ../test_defines.mk

LDFLAGS += -Wl,--wrap=retrieve_sfp_data

TARGET = $(OBJDIR)/test-tr181-sfp
$(info $(TARGET))
SOURCES += $(wildcard ./*.c)
OBJECTS = $(addprefix $(OBJDIR)/,$(notdir $(SOURCES:.c=.o)))

include ../test_targets.mk
