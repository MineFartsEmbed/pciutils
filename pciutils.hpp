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

#include <vector>
#include <fstream>
#include <cstdlib>
#include <filesystem>
#include <string>

#include "pciutils/pci_ids.h"

#ifdef _WIN32

    #pragma comment(lib, __FILE__ "\\..\\pci.lib")

    #pragma comment(lib, "cfgmgr32.lib")
    #pragma comment(lib, "advapi32.lib")

    #include "win.hpp"

#endif

#include "pci.h"

namespace fs = std::filesystem;

namespace pciutils {

    // --- Enums ---
    using ::pci_access_type;
    using ::pci_lookup_mode;

    // --- Structures ---
    using ::pci_access;
    using ::pci_param;
    using ::pci_dev;
    using ::pci_msi_routing;
    using ::pci_cap;
    using ::pci_filter;

    // --- Functions ---
    using ::pci_alloc;
    using ::pci_init;
    using ::pci_cleanup;
    using ::pci_scan_bus;
    using ::pci_get_dev;
    using ::pci_free_dev;
    using ::pci_lookup_method;
    using ::pci_get_method_name;
    using ::pci_get_param;
    using ::pci_set_param;
    using ::pci_walk_params;
    using ::pci_read_byte;
    using ::pci_read_word;
    using ::pci_read_long;
    using ::pci_read_vpd;
    using ::pci_write_byte;
    using ::pci_write_word;
    using ::pci_write_long;
    using ::pci_read_block;
    using ::pci_write_block;
    using ::pci_fill_info;
    using ::pci_get_string_property;
    using ::pci_setup_cache;
    using ::pci_find_cap;
    using ::pci_find_cap_nr;
    using ::pci_filter_init;
    using ::pci_filter_parse_slot;
    using ::pci_filter_parse_id;
    using ::pci_filter_match;
    using ::pci_filter_has_slot;
    using ::pci_filter_has_id;
    using ::pci_lookup_name;
    using ::pci_load_name_list;
    using ::pci_free_name_list;
    using ::pci_set_name_list_path;
    using ::pci_id_cache_flush;

    using str = std::string;

    void pci_load_name_list2(pci_access* pacc) {
        if (pci_load_name_list(pacc)) return;

        #ifdef _WIN32
            char temp_dir[MAX_PATH];
            GetTempPathA(MAX_PATH, temp_dir);

            fs::path temp_file = fs::path(temp_dir) / "baked_pci.ids";
            
            if (!fs::exists(temp_file)) { 
                std::ofstream out(temp_file, std::ios::binary);
                out.write(reinterpret_cast<const char*>(pci_ids), pci_ids_len);
                out.close();
            }
            
            pci_set_name_list_path(pacc, const_cast<char*>(temp_file.string().c_str()), 0);

            pci_load_name_list(pacc);

        #endif
        
    }

    str pci_lookup_name2(pci_access *pacc, pci_dev* dev, int flags) {
        char buffer[512];
        char* value = pci_lookup_name(
            pacc,
            buffer, sizeof(buffer),
            flags | PCI_LOOKUP_NO_NUMBERS,
            dev->vendor_id,
            dev->device_id
        );
        return value ? std::string(value) : std::string{};
    }

    template <typename... Ints>
    inline bool is_off(Ints... hexs) {
        return ((hexs == 0x0000 || hexs == 0xFFFF) && ...);
    }

    using pci_devs = std::vector<pci_dev>;

    inline pci_devs get_devices() {
        pci_devs local_list;

        struct pci_access *pacc = pci_alloc();
        pci_init(pacc);
        pci_load_name_list2(pacc);
        pci_scan_bus(pacc);

        for (struct pci_dev *src = pacc->devices; src; src = src->next) {

            pci_fill_info(src, PCI_FILL_IDENT | PCI_FILL_CLASS | PCI_FILL_IO_FLAGS | PCI_FILL_CAPS);

            if (is_off(src->vendor_id, src->device_id)) continue;
            
            pci_dev dst{};
            dst.device_id = src->device_id;
            dst.vendor_id = src->vendor_id;
            dst.device_class = src->device_class;
            
            dst.vendor_name = pci_lookup_name2(pacc, src, PCI_LOOKUP_VENDOR);
            dst.device_name = pci_lookup_name2(pacc, src, PCI_LOOKUP_DEVICE);

            #ifdef _WIN32
                dst.lanes = GetWindowsPcieLanesInfo(src->bus, src->dev);
            #else
                if (pci_cap* cap = pci_find_cap(src, PCI_CAP_ID_EXP, PCI_CAP_NORMAL); cap != nullptr) {
                    uint16_t link = pci_read_word(src, cap->addr + PCI_EXP_LNKSTA);
                    dst.lanes = (link & PCI_EXP_LNKSTA_WIDTH) >> 4;
                }
            #endif

            local_list.push_back(std::move(dst));
        }

        pci_cleanup(pacc);
        return local_list;
    }

}

