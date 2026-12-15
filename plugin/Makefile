CXXFLAGS ?= -O2
PKGS = pixman-1 libdrm hyprland pangocairo libinput libudev wayland-server xkbcommon

all: cdl.so

cdl.so: main.cpp
	$(CXX) -shared -fPIC $(CXXFLAGS) -std=c++2b main.cpp -o $@ $$(pkg-config --cflags $(PKGS))

.PHONY: all
