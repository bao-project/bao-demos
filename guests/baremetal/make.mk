baremetal_repo:=https://github.com/bao-project/bao-baremetal-guest.git
baremetal_branch:=demo

ifeq ($(PLATFORM),rpi5)
baremetal_src:=$(wrkdir_src)/baremetal-rpi5-port-v2
baremetal_revision:=2abb46f1049c3064cec07aac30df7527598c8fb6
baremetal_patch:=$(bao_demos)/guests/baremetal/patches/rpi5.patch
else
baremetal_src:=$(wrkdir_src)/baremetal
endif

$(baremetal_src):
	git clone $(baremetal_repo) $@ --branch $(baremetal_branch)
ifeq ($(PLATFORM),rpi5)
	git -C $@ checkout --detach $(baremetal_revision)
	git -C $@ apply --check $(baremetal_patch)
	git -C $@ apply $(baremetal_patch)
endif

baremetal_bin:=$(baremetal_src)/build/$(PLATFORM)/baremetal.bin

define build-baremetal
$(strip $1): $(baremetal_src)
	$(MAKE) -C $(baremetal_src) PLATFORM=$(PLATFORM) $(strip $2)
	cp $(baremetal_bin) $$@
endef
