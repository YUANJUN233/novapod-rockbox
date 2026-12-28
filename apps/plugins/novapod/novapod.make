NOVAPODSRCDIR := $(APPSDIR)/plugins/novapod
NOVAPODBUILDDIR := $(BUILDDIR)/apps/plugins/novapod

ROCKS += $(NOVAPODBUILDDIR)/novapod.rock

NOVAPOD_SRC := $(call preprocess, $(NOVAPODSRCDIR)/SOURCES)
NOVAPOD_OBJ := $(call c2obj, $(NOVAPOD_SRC))

# add source files to OTHER_SRC to get automatic dependencies
OTHER_SRC += $(NOVAPOD_SRC)

$(NOVAPODBUILDDIR)/novapod.rock: $(NOVAPOD_OBJ)
