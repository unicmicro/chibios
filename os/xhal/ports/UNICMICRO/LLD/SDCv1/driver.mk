ifeq ($(USE_SMART_BUILD),yes)
ifneq ($(findstring HAL_USE_SDC TRUE,$(HALCONF)),)
PLATFORMSRC += $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SDCv1/hal_sdc_lld.c
endif
else
PLATFORMSRC += $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SDCv1/hal_sdc_lld.c
endif

PLATFORMINC += $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SDCv1
