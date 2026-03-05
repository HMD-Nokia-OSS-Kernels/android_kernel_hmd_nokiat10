#SPRD CODEC

SPRD_SOUND_TREE := drivers/unisoc_platform/audio/sprd
ccflags-y += -I$(srctree)/$(SPRD_SOUND_TREE)/codec/sprd

#for AWINIC AW889X Smart K PA
snd-soc-sprd-codec-aw87xxx-objs   := aw87xxx.o aw87xxx_monitor.o aw_bin_parse.o
obj-$(CONFIG_SND_SOC_AW87XXX) += snd-soc-sprd-codec-aw87xxx.o