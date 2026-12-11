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

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "cfgmgr32.lib")

#include <cstring>
#include <filesystem>
#include <fstream>

#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <initguid.h>
#include <devpkey.h>
#include <pciprop.h>

#pragma pack(push, 8)
    #include "pciutils/pci.h"
#pragma pack(pop)

namespace pciutils {

    namespace fs = std::filesystem;

    inline int getUINumber(DEVINST currentInstance) {

        ULONG uiNumber = 0;
        ULONG dataType = 0;
        ULONG bufferSize = sizeof(uiNumber);

        CONFIGRET cr = CM_Get_DevNode_Registry_PropertyA(
            currentInstance, 
            CM_DRP_UI_NUMBER,
            &dataType,
            &uiNumber,
            &bufferSize,
            0
        );

        if (cr == CR_SUCCESS && uiNumber != 0xFFFFFFFF) {
            return static_cast<int>(uiNumber);
        } else return -1;

    }

    inline int getDevRegProp(
        HDEVINFO hDevInfo, 
        PSP_DEVINFO_DATA pDevInfoData, 
        DWORD propertyId
    ) {
        DWORD value = 0;
        BOOL prop = SetupDiGetDeviceRegistryPropertyA(
            hDevInfo, 
            pDevInfoData, 
            propertyId, 
            NULL, 
            reinterpret_cast<PBYTE>(&value), 
            sizeof(value), 
            NULL
        );
        return prop ? static_cast<int>(value) : -1;
    }

    inline int getBusNumber(
        HDEVINFO hDevInfo,
        PSP_DEVINFO_DATA pDevInfoData
    ) {
        return getDevRegProp(hDevInfo, pDevInfoData, SPDRP_BUSNUMBER);
    }

    inline int getDevNumber(
        HDEVINFO hDevInfo,
        PSP_DEVINFO_DATA pDevInfoData
    ) {
        int address = getDevRegProp(hDevInfo, pDevInfoData, SPDRP_ADDRESS);
        return (address == -1) 
            ? -1
            : (address >> 16) & 0xFFFF;
    }

    inline HDEVINFO getHDEVINFO() {
        return SetupDiGetClassDevsA(
            NULL, "PCI", NULL, 
            DIGCF_PRESENT | DIGCF_ALLCLASSES
        );
    }

    inline DEVINST FindDeviceInstance(HDEVINFO hDevInfo, int bus, int dev) {

        SP_DEVINFO_DATA devInfoData;
        devInfoData.cbSize = sizeof(SP_DEVINFO_DATA);

        for (DWORD i = 0; SetupDiEnumDeviceInfo(hDevInfo, i, &devInfoData); ++i) {
            if (bus == getBusNumber(hDevInfo, &devInfoData) &&
                dev == getDevNumber(hDevInfo, &devInfoData)
            ) return devInfoData.DevInst;
        }

        return 0;
    }

    inline int GetPcieLanesInfo(struct pci_dev* src) {

        HDEVINFO hDevInfo = getHDEVINFO();
        DEVINST devInst = FindDeviceInstance(hDevInfo, src->bus, src->dev);

        int laneCount = -1;
        if (devInst != 0) {

            DEVPROPTYPE propType;
            ULONG lanesValue = 0;
            ULONG propSize = sizeof(lanesValue);

            CONFIGRET cr = CM_Get_DevNode_PropertyW(
                devInst,
                &DEVPKEY_PciDevice_CurrentLinkWidth,
                &propType,
                reinterpret_cast<PBYTE>(&lanesValue),
                &propSize,
                0
            );

            if (cr == CR_SUCCESS)
                laneCount = static_cast<int>(lanesValue);
            
        }

        SetupDiDestroyDeviceInfoList(hDevInfo);
        return laneCount;
    }

    inline int GetPcieSlotInfo(struct ::pci_dev* src) {

        HDEVINFO hDevInfo = getHDEVINFO();
        if (hDevInfo == INVALID_HANDLE_VALUE) return -1;

        DEVINST devInst = FindDeviceInstance(hDevInfo, src->bus, src->dev);
        int slot = (devInst != 0) ? getUINumber(devInst) : -1;

        SetupDiDestroyDeviceInfoList(hDevInfo);
        return slot;
    }

    inline void pci_load_name_list2(pci_access* pacc) {
        if (pci_load_name_list(pacc)) return;

        char temp_dir[MAX_PATH];
        GetTempPathA(MAX_PATH, temp_dir);

        fs::path temp_file = fs::path(temp_dir) / "baked_pci.ids";
        
        if (!fs::exists(temp_file)) { 
            std::ofstream out(temp_file, std::ios::binary);
            out.write(reinterpret_cast<const char*>(pci_ids), pci_ids_len);
            out.close();
        }
        
        pci_set_name_list_path(pacc, _strdup(temp_file.string().c_str()), 1);

        pci_load_name_list(pacc);

    }

}
