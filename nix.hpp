/*
 *	The PCI Library
 *
 *	Copyright (c) 2026 Phil Hunt <philiphuntiv@gmail.com>
 *
 *	Can be freely distributed and used under the terms of the GNU GPL v2+
 *
 *	SPDX-License-Identifier: GPL-2.0-or-later
 */
#pragma once

#include <cstdint>

#include "pciutils/pci.h"

namespace pciutils {

    inline int GetPcieLanesInfo(struct ::pci_dev* src) {
        pci_cap* cap = pci_find_cap(src, PCI_CAP_ID_EXP, PCI_CAP_NORMAL);
        if (cap != nullptr) {
            uint16_t link = pci_read_word(src, cap->addr + PCI_EXP_LNKSTA);
            return (link & PCI_EXP_LNKSTA_WIDTH) >> 4;
        }
        return -1;
    }

}
