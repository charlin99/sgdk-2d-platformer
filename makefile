.DEFAULT_GOAL := all
GDK ?= D:/sgdk211

# Run before SGDK reads source dependencies, including parallel builds.
COLLISION_RESULT := $(shell powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/generate-collision.ps1 && echo COLLISION_OK)
ifeq ($(findstring COLLISION_OK,$(COLLISION_RESULT)),)
$(error Could not generate collision data; check the Tiled collision properties)
endif

include $(GDK)/makefile.gen

# Rescomp does not list external TSX files in its dependency file.
out/res/resources.o: $(wildcard res/*.tsx)
