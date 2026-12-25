# Required platform files.
PLATFORMSRC := $(CHIBIOS)/os/xhal/ports/common/ARMCMx/nvic.c \
               $(CHIBIOS)/os/hal/ports/UNICMICRO/common/UM324xF/um32_clocks.c \
               $(CHIBIOS)/os/xhal/ports/UNICMICRO/UM324xF/um32_isr.c \
               $(CHIBIOS)/os/xhal/ports/UNICMICRO/UM324xF/hal_lld.c

# Required include directories.
PLATFORMINC := $(CHIBIOS)/os/xhal/ports/common/ARMCMx \
               $(CHIBIOS)/os/xhal/ports/UNICMICRO/UM324xF \
               $(CHIBIOS)/os/hal/ports/UNICMICRO/common/UM324xF \
               $(CHIBIOS)/os/hal/ports/UNICMICRO/common/LLD

# Optional platform files.
ifeq ($(USE_SMART_BUILD),yes)

# Configuration files directory
ifeq ($(HALCONFDIR),)
  ifeq ($(CONFDIR),)
    HALCONFDIR = .
  else
    HALCONFDIR := $(CONFDIR)
  endif
endif

HALCONF := $(strip $(shell cat $(HALCONFDIR)/xhalconf.h | grep -E "\#define"))

else
endif

# Drivers compatible with the platform.
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/ADCv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/CANv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/CRYPv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/DACv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/DMAv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/EFLv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/ETHv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SYSTICKv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/GPIOv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/I2Cv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/I2Sv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/RTCv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SDCv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/SPIv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/TIMv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/TRNGv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/UARTv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/USBv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/WDGv1/driver.mk
include $(CHIBIOS)/os/xhal/ports/UNICMICRO/LLD/WSPIv1/driver.mk

# Shared variables
ALLCSRC += $(PLATFORMSRC)
ALLINC  += $(PLATFORMINC)
