/* _NVRM_COPYRIGHT_BEGIN_
 *
 * Copyright 2009-2019 by NVIDIA Corporation.  All rights reserved.  All
 * information contained herein is proprietary and confidential to NVIDIA
 * Corporation.  Any use, reproduction, or disclosure without the written
 * permission of NVIDIA Corporation is prohibited.
 *
 * _NVRM_COPYRIGHT_END_
 */

#ifndef UCODE_POSTCODES_H
#define UCODE_POSTCODES_H


/* ------------ uCode POST for fwseclic  --------------------------------
  fwseclic uCode POST Code has following parts:
      1.  Error Code for HULK Processing                                                  NV_PBUS_VBIOS_SCRATCH(5)  bit 9:0
      2.  Error Code for BIOS Cert Verificaiton                                           NV_PBUS_VBIOS_SCRATCH(5)  bit 25:16
      3.  Error Code for UGPU License processing.                                         NV_PBUS_VBIOS_SCRATCH(6)  bit 9:0
      4.  uCode execution Progress Code, recording fwseclic uCode execution process.      NV_PBUS_VBIOS_SCRATCH(5)  bit 15:12
      5.  uCode feature execution code, recording executed features in the uCode.         NV_PBUS_VBIOS_SCRATCH(5)  bit 31:28

  This set of defines is used by fwseclic to support uCode POST Code.
  Scratch registers used are defined in //src/sw/main/bios/core84/etc/scratch.xml
------------------------------------------------------------------------------------------*/
#define NV_UCODE_POST_CODE_FWSECLIC_BASE                             NV_PBUS_VBIOS_SCRATCH
#define NV_UCODE_POST_CODE_FWSECLIC_REG                                       0x5      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(5)
#define NV_UCODE_POST_CODE_FWSECLIC_HULK_ERR_CODE                             9:0      //  error code, for HULK verification and Processing. Defined in NV_UCODE_ERR_CODE_TYPE
#define NV_UCODE_POST_CODE_FWSECLIC_RSVD1                                   11:10      //  Reserved area 1
#define NV_UCODE_POST_CODE_FWSECLIC_PROG                                    15:12      //  fwseclic uCode execution progress code
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_NOT_STARTED                  0x00000000
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_STARTED                      0x00000001
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_IN_SECUREMODE                0x00000002
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_HULK_PROCESS_COMPLETE        0x00000003
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_VBIOS_VERIFY_COMPLETE        0x00000004
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_EXIT_SECUREMODE              0x00000005
#define NV_UCODE_POST_CODE_FWSECLIC_SET_GPU_DEVICE_ID_COMPLETE        0x00000006
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_COMPLETE                     0x00000008
#define NV_UCODE_POST_CODE_FWSECLIC_PROG_ABORTED                      0x00000009
#define NV_UCODE_POST_CODE_FWSECLIC_BIOSCERT_ERR_CODE                      25:16        //  error code, for BIOS Cert verification. defined in NV_UCODE_ERR_CODE_TYPE
#define NV_UCODE_POST_CODE_FWSECLIC_RSVD2                                  27:26        //  Reserved area 2
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT                                   31:28        //  fwseclic feature execution code field 0
                                                                                        //  Each bit defined as a feature. fwseclic sets the bit when feature has been invoked.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_BIOSCERT                          28:28        //  BIOS Cert feature has been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_BIOSCERT_YES                 0x00000001
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_HULK                              29:29        //  HULK License processing has been been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_HULK_YES                     0x00000001
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_UGPU                              30:30        //  UGPU License processing has been been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_UGPU_YES                     0x00000001
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_DEVID_OVERRIDE                    31:31        // Devid Override (List | Variant ROM) has been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_DEVID_OVERRIDE_YES           0x00000001

#define NV_UCODE_POST_CODE_FWSECLIC_REG1                                     0x6        //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(6)
#define NV_UCODE_POST_CODE_FWSECLIC_UGPU_ERR_CODE                            9:0        //  error code, for HULK Process verification. defined in NV_UCODE_ERR_CODE_TYPE

/* -------------- Return Error Codes for each command handler --------------*/
// Note:  The keyword in error codes:  CERT2x and BCRT2x all refer to BIOS Cert Block Version 2.x in BIOS Cert project.
//                                     CERT refer to License/Certificate,  including HULK, BIOS Cert, Nvflash and others used License/Certificate
//        To make things clear, for error codes related to BIOS Cert Block,  newer error code changed to use BCRT2x keyword only

typedef enum
{
        NV_UCODE_ERR_CODE_CMD_NOERROR = 0,
        NV_UCODE_ERR_CODE_CMD_TIMEOUT,                                        // 0x1
        NV_UCODE_ERR_CODE_CMD_DEPENDENCY,                                     // 0x2
        NV_UCODE_ERR_CODE_CMD_EID_RD_ERROR,                                   // 0x3
        NV_UCODE_ERR_CODE_CMD_ERD_BUF_WR_ERROR,                               // 0x4
        NV_UCODE_ERR_CODE_CMD_EWR_BUF_RD_ERROR,                               // 0x5
        NV_UCODE_ERR_CODE_CMD_UNSUPPORTED_GPU,                                // 0x6
        NV_UCODE_ERR_CODE_CMD_UNSUPPORTED_COMMAND,                            // 0x7
        NV_UCODE_ERR_CODE_CMD_UNSUPPORTED_PARAMETER,                          // 0x8
        NV_UCODE_ERR_CODE_CMD_SECURE_REV_LOCK_VIOLATION,                      // 0x9
        NV_UCODE_ERR_CODE_LOAD_VBIOS_VERIFY_UCODE_FAIL,                       // 0xA
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_DEBUG_FUSE_BOARD,                  // 0xB
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_DEVID_FAIL,                        // 0xC
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_CERT_NOT_FOUND,                    // 0xD
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_CERT_PARSE_FAIL,                   // 0xE
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_CERT_VERIFY_FAIL,                  // 0xF
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_HAT_FAIL,                          // 0x10
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_BIOS_SIG_FAIL,                     // 0x11
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_HULK_INIT_FAIL,                    // 0x12
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_HULK_KA_NOT_FOUND,                 // 0x13
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_HULK_TYPE_INVALID,                 // 0x14
        NV_UCODE_ERR_CODE_CMD_VBIOS_VERIFY_HULK_SIG_INVALID,                  // 0x15
        NV_UCODE_ERR_CODE_CERT_UNKNOWN_ERROR,                                 // 0x16
        NV_UCODE_ERR_CODE_CERT_EXT_NOT_FOUND,                                 // 0x17
        NV_UCODE_ERR_CODE_CERT_SIGNATURE_NOT_FOUND,                           // 0x18
        NV_UCODE_ERR_CODE_CERT_RSA1K_SIGNATURE_INVALID,                       // 0x19
        NV_UCODE_ERR_CODE_CERT_EXT_NO_SUB_STRUCT_FOUND,                       // 0x1a
        NV_UCODE_ERR_CODE_CERT_UNSUPPORTED_VERSION,                           // 0x1b
        NV_UCODE_ERR_CODE_CERT_NO_EXTENSION_EXIST,                            // 0x1c
        NV_UCODE_ERR_CODE_CERT_T7QV1_PAYLOAD_SIZE_ERROR,                      // 0x1d
        NV_UCODE_ERR_CODE_CERT_T7_SW_FEATURE_PAYLOAD_SIZE_ERROR,              // 0x1e
        NV_UCODE_ERR_CODE_CERT_T7_UNSUPPORTED_HW_STRUCT_VERSION,              // 0x1f
        NV_UCODE_ERR_CODE_CERT_T7_EXTENSIONS_NUM_EXCEED_LIMIT,                // 0x20
        NV_UCODE_ERR_CODE_CERT_UGPU_PERSONALITY_MIS_MATCH,                    // 0x21
        NV_UCODE_ERR_CODE_CERT_UNKNOWN_HULK_FEATURE,                          // 0x22
        NV_UCODE_ERR_CODE_CERT_HULK_ECID_MISMATCH,                            // 0x23
        NV_UCODE_ERR_CODE_CERT_HULK_ECID_ENCODING_UNKNOWN,                    // 0x24
        NV_UCODE_ERR_CODE_ECID_ENCODING_ALGO_UNKNOWN,                         // 0x25
        NV_UCODE_ERR_CODE_CERT_T7_REG_OVERRIDE_TYPE_UNKNOWN,                  // 0x26
        NV_UCODE_ERR_CODE_LICVERIFY_UNSUPPORTED_LIC_TYPE,                     // 0x27
        NV_UCODE_ERR_CODE_UNSUPPORTED_CONFIG,                                 // 0x28
        NV_UCODE_ERR_CODE_BSI_INFO_BRSS_INVALID,                              // 0x29
        NV_UCODE_ERR_CODE_IMEM_TO_DMEM_COPY_INVALID_PARA,                     // 0x2A
        NV_UCODE_ERR_CODE_DERIVED_KEY_TYPE_INVALID,                           // 0x2B
        NV_UCODE_ERR_CODE_UCODE_NOT_IN_HS_MODE,                               // 0x2C
        NV_UCODE_ERR_CODE_VBIOS_DEVINIT_OFFSETS_INVALID,                      // 0x2D
        NV_UCODE_ERR_CODE_VBIOS_DEVINIT_SIG_INVALID,                          // 0x2E  This code used by older uCode.
                                                                              //       Now moved to _DEVINIT_TABLES_SIG_INVALID and _DEVINIT_SCRIPTS_SIG_INVALID
                                                                              //       to differentiate devinit script and table signature failure
        NV_UCODE_ERR_CODE_CERT_HULK_DEVID_MISMATCH,                           // 0x2F
        NV_UCODE_ERR_CODE_CERT_HULK_NO_ID_MATCH_FOUND,                        // 0x30
        NV_UCODE_ERR_CODE_CERT_HULK_DATA_BUFFER_TOO_SMALL,                    // 0x31
        NV_UCODE_ERR_CODE_CERT_HULK_INFOROM_NOT_FOUND,                        // 0x32
        NV_UCODE_ERR_CODE_CERT_HULK_INFOROM_UL_GLOB_NOT_FOUND,                // 0x33
        NV_UCODE_ERR_CODE_CERT_HULK_INFOROM_HLK_OBJ_NOT_VALID,                // 0x34
        NV_UCODE_ERR_CODE_CERT_UGPU_LICENSE_PROCESSING_FAILED,                // 0x35
        NV_UCODE_ERR_CODE_UGPU_PROCESSING_FAILED_INVALID_ULF_OBJECT,          // 0x36
        NV_UCODE_ERR_CODE_UGPU_PROCESSING_FAILED_INVALID_UPR_OBJECT,          // 0x37
        NV_UCODE_ERR_CODE_CERT20_INTBLK_VDPA_HEADER_INVALID,                  // 0x38
        NV_UCODE_ERR_CODE_CERT20_INTBLK_INT_SIG_HEADER_INVALID,               // 0x39
        NV_UCODE_ERR_CODE_CERT20_INTBLK_INT_SIG_CRYPTO_UNDEFINED,             // 0x3a
        NV_UCODE_ERR_CODE_CERT20_VDPA_UNEXPECTED_MAJOR_TYPE,                  // 0x3b
        NV_UCODE_ERR_CODE_CERT20_VDPA_UNEXPECTED_MINOR_TYPE,                  // 0x3c
        NV_UCODE_ERR_CODE_CERT20_VDPA_ENTRY_SIZE_LARGER_THAN_DATA_BUFFER,     // 0x3d
        NV_UCODE_ERR_CODE_CERT20_VDPA_UNEXPECTED_CODE_TYPE,                   // 0x3e
        NV_UCODE_ERR_CODE_CERT20_VDPA_NOT_FINALIZED,                          // 0x3f
        NV_UCODE_ERR_CODE_CERT20_VDPA_SIG_INVALID,                            // 0x40
        NV_UCODE_ERR_CODE_CERT20_VDPA_ENTRY_NOT_FOUND,                        // 0x41
        NV_UCODE_ERR_CODE_CERT20_VDPA_CERT_INTBLK_MISMATCH,                   // 0x42
        NV_UCODE_ERR_CODE_CERT20_VDPA_ENTRY_FOUND_DATA_MISMATCH,              // 0x43
        NV_UCODE_ERR_CODE_CERT20_VDPA_DATA_INVALID,                           // 0x44
        NV_UCODE_ERR_CODE_CERT20_VDPA_FLASH_SIZE_LARGER_THAN_EXPECTED,        // 0x45
        NV_UCODE_ERR_CODE_CERT20_VDPA_DEVID_MISMATCH,                         // 0x46
        NV_UCODE_ERR_CODE_VBIOS_DEVINIT_TABLES_SIG_INVALID,                   // 0x47
        NV_UCODE_ERR_CODE_VBIOS_DEVINIT_SCRIPTS_SIG_INVALID,                  // 0x48
        NV_UCODE_ERR_CODE_FWSECLIC_PCI_EXP_ROM_NOT_FOUND,                     // 0x49
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_LICENSE_NOT_PRESENT,                // 0x4a
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_LICENSE_KA_NOT_FOUND,               // 0x4b
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_LICENSE_TYPE_INVALID,               // 0x4c
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_3AES_SIG_MISMATCH_WITH_GPU_FUSE,    // 0x4d
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_NO_3AES_SIG,                        // 0x4e
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_LICENSE_HULK_AES_SIG_INVALID,       // 0x4f
        NV_UCODE_ERR_CODE_VERIFY_ENG_HULK_LICENSE_NVF_ENG_AES_SIG_INVALID,    // 0x50
        NV_UCODE_ERR_CODE_CHECK_ERASE_LICENSE_ERASE_DISALLOWED,               // 0x51
        NV_UCODE_ERR_CODE_CMD_PREP_LICENSE_SIZE_OVERFLOW,                     // 0x52
        NV_UCODE_ERR_CODE_CMD_EWR_NO_ERASE_NOT_PERMITTED,                     // 0x53
        NV_UCODE_ERR_CODE_CMD_EWR_NO_VERIFY_NOT_PERMITTED,                    // 0x54
        NV_UCODE_ERR_CODE_CMD_ESE_NOT_PERMITTED,                              // 0x55
        NV_UCODE_ERR_CODE_CMD_ECE_NOT_PERMITTED,                              // 0x56
        NV_UCODE_ERR_CODE_CERT20_VDPA_UNEXPECTED_INSTANCE,                    // 0x57
        NV_UCODE_ERR_CODE_DEVID_MATCH_LIST_MORE_DEVIDS_THAN_BUFFERS,          // 0x58
        NV_UCODE_ERR_CODE_DEVID_MATCH_LIST_SIG_INVALID,                       // 0x59
        NV_UCODE_ERR_CODE_DEVID_MATCH_LIST_DEVID_MATCH_FAILED,                // 0x5a
        NV_UCODE_ERR_CODE_DEVID_MATCH_LIST_DEVID_NOT_FOR_THE_GPU,             // 0x5b
        NV_UCODE_ERR_CODE_DEVID_MATCH_LIST_DEVID_OUT_OF_HAT_COVERAGE,         // 0x5c
        NV_UCODE_ERR_CODE_PUSH_POLL_DMEM_COPY_BUFFER_OVERFLOW,                // 0x5d
        NV_UCODE_ERR_CODE_PUSH_POLL_DMEM_COPY_DATA_OUT_OF_RANGE,              // 0x5E
        NV_UCODE_ERR_CODE_CERT20_INTBLK_VDPA_BLOCK_OVERSIZE,                  // 0x5F
        NV_UCODE_ERR_CODE_VERIFY_LICENSE_UGPU_SIG_INVALID,                    // 0x60
        NV_UCODE_ERR_CODE_CERT_HULK_OPCODE_UNDEFINED,                         // 0x61
        NV_UCODE_ERR_CODE_CERT_HULK_REG_READ_BACK_VERIFY_MISMATCH,            // 0x62
        NV_UCODE_ERR_CODE_CERT_HULK_REG_RMW_RBV_READ_BACK_VERIFY_MISMATCH,    // 0x63
        NV_UCODE_ERR_CODE_PRI_TRANSACTION_ERROR,                              // 0x64
        NV_UCODE_ERR_CODE_HULK_INST_IN_SYS_VERIFICATION_FAILED,               // 0x65
        NV_UCODE_ERR_CODE_SEC2MUTEX_DISPATCHER_BRSS_MUTEX_ACQUIRE_FAILED,     // 0x66
        NV_UCODE_ERR_CODE_SEC2MUTEX_DISPATCHER_BRSS_MUTEX_RELEASE_FAILED,     // 0x67
        NV_UCODE_ERR_CODE_SECURE_DATA_GENERIC_HEADER_NOT_FOUND,               // 0x68
        NV_UCODE_ERR_CODE_SECURE_DATA_SIGNATURE_INVALID,                      // 0x69
        NV_UCODE_ERR_CODE_CERT_HULK_STRICT_ID_DEVID_MISMATCH,                 // 0x6a
        NV_UCODE_ERR_CODE_CERT_HULK_STRICT_ID_ECID_MISMATCH,                  // 0x6b
        NV_UCODE_ERR_CODE_CMD_EWR_OK_TO_FLASH_CHECK_FAILED,                   // 0x6c
        NV_UCODE_ERR_CODE_CERT20_NVF_DMEM_SIG_INVALID,                        // 0x6d
        NV_UCODE_ERR_CODE_HW_SPI_TIMEOUT,                                     // 0x6e
        NV_UCODE_ERR_CODE_COPY_BUFFER_MAX_NUMBER_REACHED,                     // 0x6f
        NV_UCODE_ERR_CODE_PUSH_POLL_DMEM_COPY_BUFFER_NULL_POINTER,            // 0x70
        NV_UCODE_ERR_CODE_FWSECLIC_BRSS_INFO_INVALID,                         // 0x71
        NV_UCODE_ERR_CODE_FWSECLIC_BRSS_WRITE_FAILED,                         // 0x72
        NV_UCODE_ERR_CODE_CERT21_FMT_HAT_ENTRY_NUMBER_INVALID,                // 0x73
        NV_UCODE_ERR_CODE_CERT21_FMT_HAT_ENTRY_FOMMATTER_TOO_LONG,            // 0x74
        NV_UCODE_ERR_CODE_CERT21_FMT_FORMATTER_DATA_BLOCK_OVER_SIZE,          // 0x75
        NV_UCODE_ERR_CODE_CERT21_FMT_UNEXPECTED_FORMATTER_TYPE,               // 0x76
        NV_UCODE_ERR_CODE_CERT21_FMT_EXCEED_FORMATTER_LENGTH,                 // 0x77
        NV_UCODE_ERR_CODE_EEPROM_OTP_DEVICE_UNSUPPORTED,                      // 0x78
        NV_UCODE_ERR_CODE_EEPROM_OTP_ERASE_NOT_PRESENT,                       // 0x79
        NV_UCODE_ERR_CODE_EEPROM_OTP_FACTORY_LOCK_NOT_PRESENT,                // 0x7a
        NV_UCODE_ERR_CODE_EEPROM_OTP_FACTORY_REGION_NOT_PRESENT,              // 0x7b
        NV_UCODE_ERR_CODE_EEPROM_OTP_USER_ADDRESS_OUT_OF_RANGE,               // 0x7c
        NV_UCODE_ERR_CODE_EEPROM_OTP_FACTORY_ADDRESS_OUT_OF_RANGE,            // 0x7d
        NV_UCODE_ERR_CODE_CERT21_CERT_VERSION_UNEXPECTED,                     // 0x7e
        NV_UCODE_ERR_CODE_CERT21_FRTS_DEVINIT_NOT_COMPLETED,                  // 0x7f
        NV_UCODE_ERR_CODE_CERT21_FRTS_SECURE_INPUT_STRUCT_VERSION_UNEXPECTED, // 0x80
        NV_UCODE_ERR_CODE_CERT21_FRTS_DMA_UNEXPECTED_MEDIA_TYPE,              // 0x81
        NV_UCODE_ERR_CODE_PLAY_READY_PDUB_SIG_INVALID,                        // 0x82
        NV_UCODE_ERR_CODE_PLAY_READY_PDUB_ENTRY_NOT_FOUND,                    // 0x83
        NV_UCODE_ERR_CODE_PLAY_READY_EXIT_FOR_DEVINIT_NOT_RUN,                // 0x84
        NV_UCODE_ERR_CODE_PLAY_READY_PDUB_PRIV_CONN_STATE_MISMATCH,           // 0x85
        NV_UCODE_ERR_CODE_PLAY_READY_OTP_ENTRY_NOT_AVAILABLE,                 // 0x86
        NV_UCODE_ERR_CODE_PLAY_READY_SEC2_MUTEX_ACQUIRE_FAILED,               // 0x87
        NV_UCODE_ERR_CODE_PLAY_READY_SEC2_MUTEX_RELEASE_FAILED,               // 0x88
        NV_UCODE_ERR_CODE_VERIFY_ENG_LICENSE_INCORRECT_TYPE,                  // 0x89
        NV_UCODE_ERR_CODE_INVALID_FALCON,                                     // 0x8A
        NV_UCODE_ERR_CODE_NUM_REPAIR_ENTRIES_EXCEEDS_MAX_ALLOWED,             // 0x8B
        NV_UCODE_ERR_CODE_INVALID_REPAIR_OBJECT,                              // 0x8C
        NV_UCODE_ERR_CODE_BCRT2x_CERT_BUFFER_OVERFLOW,                        // 0x8D
        NV_UCODE_ERR_CODE_BCRT2x_HAT_ENTRIES_BUFFER_OVERFLOW,                 // 0x8E
        NV_UCODE_ERR_CODE_BCRT2x_HAT_HEADER_OVER_SIZE,                        // 0x8F
        NV_UCODE_ERR_CODE_BCRT2x_RSA_SIG_HEADER_OVER_SIZE,                    // 0x90
        NV_UCODE_ERR_CODE_EEPROM_WRITE_PROTECT_MODE_ENABLED,                  // 0x91
        NV_UCODE_ERR_CODE_BCRT2X_CERT_BLOCK_VERSION_UNEXPECTED,               // 0x92
        NV_UCODE_ERR_CODE_BCRT2X_CERT_CONTROL_HEADER_OVERFLOW,                // 0x93
        NV_UCODE_ERR_CODE_BCRT2X_MAX_SECURITYZONE_REACHED,                    // 0x94
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURES_SIZE_CHECK_FAILED,   // 0x95
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIG_STRUCT_SIZE_CHECK_FAILED,   // 0x96
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIG_ZONE_NUM_INVALID,           // 0x97
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIG_ALGO_INVALID,               // 0x98
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_BUILT_IN_SEC_ZONE_MISSING,      // 0x99
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURE_INVALID,              // 0x9A
        NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIG_NOT_FOUND,                  // 0x9B
        NV_UCODE_ERR_CODE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH,             // 0x9C
        NV_UCODE_ERR_CODE_BCRT2X_VDPA_INTBLK_ENTRIES_NUM_EXCEED_MAX           // 0x9D
} NV_UCODE_ERR_CODE_TYPE;

#define NV_UCODE_POST_CODE_FWSECLIC_FEAT1                                  11:10        //  fwseclic feature execution code field 1
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_RM_HULK                           10:10        //  HULK License from RM/MODS processing has been been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_RM_HULK_YES                  0x00000001
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_FRTS                              11:11        //  runtime security has been executed.
#define NV_UCODE_POST_CODE_FWSECLIC_FEAT_FRTS_YES                     0x00000001

//
// Error code field in the code that have other status fields on upper bits
//
#define NV_UCODE_ERR_CODE_FIELD                                      9:0

// The following defines are for boot verification status reporting.
// Keeping bits 15:12 for this to be in sync with the FWSECLIC_STAT field
#define NV_UCODE_STATUS_BOOT_VERIF_STAT                             15:12
#define NV_UCODE_STATUS_BOOT_VERIF_STAT_DEFAULT                     0x00000000
#define NV_UCODE_STATUS_BOOT_VERIF_STAT_VALID_OC_HULK               0x00000001
#define NV_UCODE_STATUS_BOOT_VERIF_STAT_VBIOS_VERIF_NOT_EXECUTED    0x00000002
#define NV_UCODE_STATUS_BOOT_VERIF_STAT_VALID_VBIOS                 0x00000003
#define NV_UCODE_STATUS_DEVID_IN_OVERRIDE_LIST                      16:16
#define NV_UCODE_STATUS_DEVID_IN_OVERRIDE_LIST_YES                    1
#define NV_UCODE_STATUS_DEVID_IN_OVERRIDE_LIST_NO                     0

#define NV_UCODE_POST_CODE_FWSECLIC_BASE                             NV_PBUS_VBIOS_SCRATCH
#define NV_UCODE_POST_CODE_FWSECLIC_REG1                                     0x6

#define NV_UCODE_POST_CODE_PREOS_PROG                                      15:12        // For PreOS uCode progress
#define NV_UCODE_POST_CODE_PREOS_PROG_NOT_STARTED                     0x00000000
#define NV_UCODE_POST_CODE_PREOS_PROG_STARTED                         0x00000001
#define NV_UCODE_POST_CODE_PREOS_PROG_EXIT                            0x00000002
#define NV_UCODE_POST_CODE_PREOS_PROG_EXIT_SECUREMODE                 0x00000003
#define NV_UCODE_POST_CODE_PREOS_PROG_ABORTED                         0x00000004
#define NV_UCODE_POST_CODE_PREOS_STAT_CODE                                 23:16        //  for PreOS init and periodic routines to report their progress and status. Defined in NV_UCODE_PREOS_STAT

typedef enum
{
        NV_UCODE_PREOS_STAT_NO_ACTIVITY = 0,
        NV_UCODE_PREOS_STAT_FANCTRL_INIT_START,                       // 0x1
        NV_UCODE_PREOS_STAT_FANCTRL_INIT_END,                         // 0x2
        NV_UCODE_PREOS_STAT_FANCTRL_PERIODIC_START,                   // 0x3
        NV_UCODE_PREOS_STAT_FANCTRL_PERIODIC_END,                     // 0x4
        NV_UCODE_PREOS_STAT_OOBMON_INIT_START,                        // 0x5
        NV_UCODE_PREOS_STAT_OOBMON_INIT_END,                          // 0x6
        NV_UCODE_PREOS_STAT_OOBMON_PERIODIC_START,                    // 0x7
        NV_UCODE_PREOS_STAT_OOBMON_PERIODIC_END,                      // 0x8
        NV_UCODE_PREOS_STAT_SWITCHER_INIT_START,                      // 0x9
        NV_UCODE_PREOS_STAT_SWITCHER_INIT_END,                        // 0xA
        NV_UCODE_PREOS_STAT_SWITCHER_PERIODIC_START,                  // 0xB
        NV_UCODE_PREOS_STAT_SWITCHER_PERIODIC_END,                    // 0xC
        NV_UCODE_PREOS_STAT_SWITCHER_SECURE_DATA_SIGNATURE_INVALID,   // 0xD
        NV_UCODE_PREOS_STAT_SWITCHER_BRSS_MUTEX_ACQUIRE_FAILED,       // 0xE
        NV_UCODE_PREOS_STAT_SWITCHER_BRSS_MUTEX_RELEASE_FAILED,       // 0xF
        NV_UCODE_PREOS_STAT_PREOS_UCODE_REVISION_INVALID,             // 0x10
        NV_UCODE_PREOS_STAT_BOARD_BINNING_SETUP_FAILED,               // 0x11
        NV_UCODE_PREOS_STAT_DPCD_AUX_INVALID_DATA,                    // 0x12
        NV_UCODE_PREOS_STAT_DPCD_AUX_HPD_ERROR,                       // 0x13
        NV_UCODE_PREOS_STAT_DPCD_INVALID_AUX_PORT,                    // 0x14
        NV_UCODE_PREOS_STAT_DPCD_AUX_RW_RETRY,                        // 0x15
        NV_UCODE_PREOS_STAT_DPCD_AUX_READ_ERROR,                      // 0x16
        NV_UCODE_PREOS_STAT_DPCD_AUX_WRITE_ERROR,                     // 0x17
        NV_UCODE_PREOS_STAT_DPCD_AUX_REPLYTYPE_DEFER,                 // 0x18
        NV_UCODE_PREOS_STAT_DPCD_AUX_DATA_OUT_OF_BOUND,               // 0x19
        NV_UCODE_PREOS_STAT_SWITCHER_BRSS_INFO_INVALID,               // 0x1A
        NV_UCODE_PREOS_STAT_SWITCHER_DEVICE_ID_MISMATCH,              // 0x1B
        NV_UCODE_PREOS_STAT_SWITCHER_BRSS_WRITE_FAILED,               // 0x1C
        NV_UCODE_PREOS_STAT_ECC_ENABLE_SETUP_FAILED,                  // 0x1D
        NV_UCODE_PREOS_STAT_INFOROMTASK_INIT_START,                   // 0x1E
        NV_UCODE_PREOS_STAT_INFOROMTASK_INIT_END,                     // 0x1F
        NV_UCODE_PREOS_STAT_RPR_FETCH_FAILED,                         // 0x20
} NV_UCODE_PREOS_STAT;

#define NV_UCODE_POST_CODE_BOOTLOADER_PROGRESS_CODE                        27:24        //  Record uCode bootloader execution progress
#define NV_UCODE_POST_CODE_BOOTLOADER_PROG_NOT_STARTED                0x00000000
#define NV_UCODE_POST_CODE_BOOTLOADER_PROG_STARTED                    0x00000001
#define NV_UCODE_POST_CODE_BOOTLOADER_PROG_EXIT                       0x00000002
#define NV_UCODE_POST_CODE_BOOTLOADER_PROG_ERROR_EXIT                 0x00000003
#define NV_UCODE_POST_CODE_BOOTLOADER_ITERATIONS                           31:28        // Record uCode Boot loader invoked times

#define NV_UCODE_POST_CODE_UCODE_BASE                              NV_PBUS_VBIOS_SCRATCH
#define NV_UCODE_POST_CODE_UDE_REG                                          0xC      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(12)
#define NV_UCODE_POST_CODE_UDE_PROG                                         3:0
#define NV_UCODE_POST_CODE_UDE_PROG_NOT_STARTED                             0x00000000
#define NV_UCODE_POST_CODE_UDE_PROG_STARTED                                 0x00000001
#define NV_UCODE_POST_CODE_UDE_PROG_DEVINIT_START                           0x00000002
#define NV_UCODE_POST_CODE_UDE_PROG_DEVINIT_COMPLETE                        0x00000003
#define NV_UCODE_POST_CODE_UDE_PROG_EXIT_SECUREMODE                         0x00000004
#define NV_UCODE_POST_CODE_UDE_PROG_EXIT                                    0x00000005
#define NV_UCODE_POST_CODE_UDE_PROG_ABORTED                                 0x00000006

#define NV_UCODE_POST_CODE_COMPACTION_REG                                   0xC      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(12)
#define NV_UCODE_POST_CODE_COMPACTION_PROG                                  7:4
#define NV_UCODE_POST_CODE_COMPACTION_PROG_NOT_STARTED                      0x00000000
#define NV_UCODE_POST_CODE_COMPACTION_PROG_STARTED                          0x00000001
#define NV_UCODE_POST_CODE_COMPACTION_PROG_COMPACT_START                    0x00000002
#define NV_UCODE_POST_CODE_COMPACTION_PROG_COMPACT_COMPLETE                 0x00000003
#define NV_UCODE_POST_CODE_COMPACTION_PROG_EXIT_SECUREMODE                  0x00000004
#define NV_UCODE_POST_CODE_COMPACTION_PROG_EXIT                             0x00000005
#define NV_UCODE_POST_CODE_COMPACTION_PROG_ABORTED                          0x00000006

#define NV_UCODE_POST_CODE_GC6_REG                                          0xC      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(12)
#define NV_UCODE_POST_CODE_GC6_PROG                                         11:8
#define NV_UCODE_POST_CODE_GC6_PROG_NOT_STARTED                             0x00000000
#define NV_UCODE_POST_CODE_GC6_PROG_STARTED                                 0x00000001
#define NV_UCODE_POST_CODE_GC6_PROG_DEVINIT_START                           0x00000002
#define NV_UCODE_POST_CODE_GC6_PROG_DEVINIT_COMPLETE                        0x00000003
#define NV_UCODE_POST_CODE_GC6_PROG_EXIT_SECUREMODE                         0x00000004
#define NV_UCODE_POST_CODE_GC6_PROG_EXIT                                    0x00000005

#define NV_UCODE_POST_CODE_UDE_ERR_CODE                                     19:12 //    The error codes are defined in GfwUcodeErrorStatus below.

enum GfwUdeUcodeErrorStatus
{
    NV_UCODE_STATUS_ERR_NONE = 0,                           // 0x0
    NV_SIGNATURE_ERR_DATA_NOT_PRESENT,                      // 0x1
    NV_SIGNATURE_TYPE_MISMATCH,                             // 0x2
    NV_SIGNATURE_ERR_DATA_SIZE_MISMATCH,                    // 0x3
    NV_SIGNATURE_ERR_DEVINIT_TABLE,                         // 0x4
    NV_SIGNATURE_ERR_DEVINIT_SCRIPT,                        // 0x5
    NV_SIGNATURE_ERR_WAR_BINARY,                            // 0x6
    NV_SIGNATURE_ERR_INVALID_VBIOS,                         // 0x7
    NV_SIGNATURE_ERR_UNALIGNED_DATA,                        // 0x8
    NV_SIGNATURE_ERR_DEVINIT_DEVICE_ID_MISMATCH,            // 0x9
    NV_UDE_CLOCK_BOOST_SEQUENCE_FAILURE,                    // 0xA
    NV_UDE_UCODE_VALIDATION_FAILURE,                        // 0xB
    NV_UCODE_PRIV_SEC_FUSE_CHECK_FAILURE,                   // 0xC
    NV_UDE_IFF_FUSE_CHECK_FAILURE,                          // 0xD
    NV_UDE_EXECUTION_ALREADY_DONE,                          // 0xE
    NV_UDE_GC6_EXECUTION_MUTEX_FAILURE,                     // 0xF
    NV_UDE_BRSS_QUERY_MUTEX_ACQUIRE_FAILURE,                // 0x10
    NV_UDE_BRSS_QUERY_MUTEX_RELEASE_FAILURE,                // 0x11
    NV_UDE_VPR_SCRATCH_WRITE_MUTEX_ACQUIRE_FAILURE,         // 0x12
    NV_UDE_VPR_SCRATCH_WRITE_MUTEX_RELEASE_FAILURE,         // 0x13
    NV_UDE_VPR_SCRUBBER_BINARY_HANDOFF_FAILURE,             // 0x14
    NV_UDE_UCODE_SECURE_DATA_SIGNATURE_INVALID,             // 0x15
    NV_UDE_UCODE_BRSS_STRUCTURE_INVALID,                    // 0x16
    NV_UDE_UCODE_UDE_VERSION_INVALID,                       // 0x17
    NV_UDE_IMEM_TO_DMEM_COPY_INVALID_PARAMETER,             // 0x18
    // 0x19 to 0xFF Reserved
};

#define NV_UCODE_POST_CODE_COMPACTION_ERR_CODE                              27:20

enum GfwCompactionUcodeErrorStatus
{
    NV_COMPACTION_ERR_NONE = 0,                             // 0x0
    NV_COMPACTION_SIGNATURE_ERR_DATA_NOT_PRESENT,           // 0x1 Actually corresponds to NV_SIGNATURE_ERR_DATA_NOT_PRESENT.
    NV_COMPACTION_SIGNATURE_TYPE_MISMATCH,                  // 0x2 Actually corresponds to NV_SIGNATURE_TYPE_MISMATCH.
    NV_COMPACTION_SIGNATURE_ERR_DATA_SIZE_MISMATCH,         // 0x3 Actually corresponds to NV_SIGNATURE_ERR_DATA_SIZE_MISMATCH.
    NV_SIGNATURE_ERR_COMPACT_SCRIPT,                        // 0x4
    NV_COMPACTION_ERR_VALIDATION,                           // 0x5
    NV_COMPACTION_ERR_MEMCPY,                               // 0x6
    NV_COMPACTION_ERR_XMEMSEL,                              // 0x7
    NV_COMPACTION_ERR_FIXUP,                                // 0x8
    NV_COMPACTION_ERR_XLAT,                                 // 0x9
    NV_COMPACTION_ERR_SIGNATURE,                            // 0xA
    NV_COMPACTION_ERR_SEC2MUTEX_RELEASE_FAILED,             // 0xB
    NV_COMPACTION_ERR_SEC2MUTEX_ACQUIRE_FAILED,             // 0xC
    NV_COMPACTION_ERR_SECURE_DATA_SIGNATURE_INVALID,        // 0xD
    NV_COMPACTION_ERR_INVALID_UCODE,                        // 0xE
    NV_COMPACTION_ERR_INVALID_ORDER_OF_EXECUTION,           // 0xF
    NV_COMPACTION_ERR_DEVICE_ID_MISMATCH,                   // 0x10
    NV_COMPACTION_ERR_BRSS_INFO_INVALID                     // 0x11
    // 0x12 to 0xFF Reserved
};

#define NV_NVFLASH_UCODE_POST_CODE_REG                                      0xC
#define NV_NVFLASH_UCODE_POST_CODE_PROG                                     31:28       //  Record NVFlash uCode execution progress
#define NV_NVFLASH_UCODE_POST_CODE_PROG_NOT_STARTED                         0x00000000
#define NV_NVFLASH_UCODE_POST_CODE_PROG_STARTED                             0x00000001
#define NV_NVFLASH_UCODE_POST_CODE_PROG_OTP_PROGRAM_START                   0x00000002
#define NV_NVFLASH_UCODE_POST_CODE_PROG_OTP_PROGRAM_COMPLETE                0x00000003
#define NV_NVFLASH_UCODE_POST_CODE_PROG_PDUB_VERIFY_START                   0x00000004
#define NV_NVFLASH_UCODE_POST_CODE_PROG_PDUB_VERIFY_COMPLETE                0x00000005
#define NV_NVFLASH_UCODE_POST_CODE_PROG_EXIT                                0x00000006
#define NV_NVFLASH_UCODE_POST_CODE_PROG_ERROR_EXIT                          0x00000007

#define NV_UCODE_POST_CODE_GC6_REG1                                         0xE      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(13)
#define NV_UCODE_POST_CODE_GC6_ERR_CODE                                     7:0

enum GfwGC6UcodeErrorStatus
{
    NV_UCODE_GC6_STATUS_ERR_NONE = 0,                       // 0x0
    NV_UCODE_GC6_ACR_BINARY_HANDOFF_FAIL,                   // 0x1
    NV_UCODE_UDE_GC6_EXECUTION_ALREADY_DONE,                // 0x2
    NV_UCODE_GC6_EXECUTION_MUTEX_FAILURE,                   // 0x3
    NV_UCODE_GC6_UCODE_VALIDATION_FAILURE,                  // 0x4
    NV_UCODE_GC6_UCODE_UNKNOWN_SW_VERSION,                  // 0x5
    NV_UCODE_GC6_UCODE_ERROR_PARITY_CHECK,                  // 0x6
    // 0x7 to 0xFF Reserved
};

#define NV_UCODE_POST_CODE_FWSECLIC_REG_0E                                  0xE      //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(14)
#define NV_UCODE_POST_CODE_FWSECLIC_FRTS_ERR_CODE                           31:16    //  Error code field for FW Runtime Security,  16 bits
                                                                                     //  Error code defined in enum NV_UCODE_ERR_CODE_TYPE

typedef enum
{
    NV_UCODE_FBFALCON_FRTS_PROG_NOT_STARTED = 0,                            // 0x0 - fbFalcon processing VBIOS DIRT table not started
    NV_UCODE_FBFALCON_FRTS_PROG_START,                                      // 0x1 - fbFalcon processing VBIOS DIRT table started
    NV_UCODE_FBFALCON_FRTS_PROG_MEMORY_INFORMATION_TABLE_PARSED,            // 0x2 - fbFalcon completed MemInfoTbl Parsing
    NV_UCODE_FBFALCON_FRTS_PROG_MEMORY_TRAINING_TABLE_PARSED,               // 0x3 - fbFalcon completed MemTrnTbl Parsing
    NV_UCODE_FBFALCON_FRTS_PROG_MEMORY_TRAINING_PATTERN_TABLE_PARSED,       // 0x4 - fbFalcon completed MemTrnPatTbl Parsing
    // more progress code here..
} NV_UCODE_FBFALCON_FRTS_PROG_CODE;

#define NV_UCODE_POST_CODE_FBFALCON_FRTS_REG11                              0x11        // scratch register offset. NV_PBUS_VBIOS_SCRATCH(17)
#define NV_UCODE_POST_CODE_FBFALCON_FRTS_ERR_CODE                           15:0        // error code generate by fbFalcon when processing VBIOS table
#define NV_UCODE_POST_CODE_FBFALCON_FRTS_PROG_CODE                          23:16       // progress code generate by fbFalcon when processing VBIOS table

//  footnote code
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_REG13                          0x13        // scratch register offset. NV_PBUS_SW_SCRATCH(19)
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_HULK                           15:0        // footnote code for HULK
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_BCRT                           31:16       // footnote code for BIOS Cert

#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_REG14                          0x14        // scratch register offset. NV_PBUS_SW_SCRATCH(20)
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_UGPU                           15:0        // footnote code for UGPU
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_FRTS                           31:16       // footnote code for FRTS

#define NV_UCODE_POST_CODE_FBFALCON_REG11                                   0x11        // scratch register offset. NV_PBUS_VBIOS_SCRATCH(17)
#define NV_UCODE_POST_CODE_FBFALCON_ERR_CODE                                15:0        // error code for booting FBFalcon

#define NV_UCODE_POST_CODE_FWSECLIC_SECUREBOOT_REG15                        0x15        // scratch register offset. NV_PBUS_SW_SCRATCH(21)
#define NV_UCODE_POST_CODE_FWSECLIC_SECUREBOOT_ERR_CODE                     15:0        // Error code for FWSECLIC Secure boot command.

#define NV_UCODE_POST_CODE_HULK_BASE                                        NV_PBUS_VBIOS_SCRATCH
#define NV_UCODE_POST_CODE_HULK_REG                                         0x15        //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(21)
#define NV_UCODE_POST_CODE_HULK_PROG                                        19:16
#define NV_UCODE_POST_CODE_HULK_PROG_NOT_STARTED                            0x00000000
#define NV_UCODE_POST_CODE_HULK_PROG_STARTED                                0x00000001
#define NV_UCODE_POST_CODE_HULK_PROG_IN_SECUREMODE                          0x00000002
#define NV_UCODE_POST_CODE_HULK_PROG_LICENSE_PROCESS_COMPLETE               0x00000003
#define NV_UCODE_POST_CODE_HULK_PROG_EXIT_SECUREMODE                        0x00000004
#define NV_UCODE_POST_CODE_HULK_PROG_COMPLETE                               0x00000005

#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_REG                              0x15        //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(21)
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG                             23:20
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_NOT_STARTED                 0x00000000
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_STARTED                     0x00000001
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_IN_SECUREMODE               0x00000002
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_LICENSE_PROCESS_COMPLETE    0x00000003
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_EXIT_SECUREMODE             0x00000004
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_PROG_COMPLETE                    0x00000005

#define NV_UCODE_POST_CODE_HULK_REG1                                        0x5         //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(5)
#define NV_UCODE_POST_CODE_HULK_ERR_CODE                                    9:0

#define NV_UCODE_POST_CODE_HULK_REG2                                        0x6         //  scratch register offset. NV_PBUS_VBIOS_SCRATCH(6)
#define NV_UCODE_POST_CODE_HULK_FEAT_RM_HULK                                10:10       //  HULK License from RM/MODS processing has been been executed.
#define NV_UCODE_POST_CODE_HULK_FEAT_RM_HULK_YES                            0x00000001

#define NV_UCODE_POST_CODE_HULK_REG3                                        0x13        // scratch register offset. NV_PBUS_SW_SCRATCH(19)
#define NV_UCODE_POST_CODE_HULK_FOOTNOTE                                    15:0        // footnote code for HULK

#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_REG1                             0x18        // scratch register offset. NV_PBUS_SW_SCRATCH(24)
#define NV_UCODE_POST_CODE_PREDEVINIT_HULK_ERR_CODE                         15:0        // Error code for HULK

#define NV_UCODE_POST_CODE_FLOORSWEEP_REG                                   0x18        // scratch register offset. NV_PBUS_SW_SCRATCH(24)
#define NV_UCODE_POST_CODE_FLOORSWEEP_GEN_ERR_CODE                          19:16       // Error code for general floorsweep module
#define NV_UCODE_POST_CODE_FLOORSWEEP_INFOROM_ERR_CODE                      23:20       // Error code for InfoROM floorsweep module
#define NV_UCODE_POST_CODE_FLOORSWEEP_RECONFIG_ERR_CODE                     27:24       // Error code for reconfig floorsweep module
#define NV_UCODE_POST_CODE_FLOORSWEEP_BIOS_TABLE_ERR_CODE                   31:28       // Error code for BIOS table floorsweep module


//  Note:  NV_PBUS_SW_SCRATCH(0x16) is used by RM

#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_REG17                          0x17     // scratch register offset. NV_PBUS_SW_SCRATCH(23)
#define NV_UCODE_POST_CODE_FWSECLIC_FOOTNOTE_SECUREBOOT                     31:0     // Footnote code for FWSECLIC Secure boot command.


/* -------------- Unified Return error codes for all GFW ucodes --------------*/
typedef enum
{
        NV_UCODE_ERR_CODE_NOERROR = 0,
        /*********  Values 0x001 to 0x1FF are reserved for Fwseclic/HULK-specific error codes.          *********/
        /*********  These values will be written to the following registers:                            *********/
        /*********  NV_UCODE_ERROR_CODE_FWSECLIC_REG_BIOSCERT_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(5)[25:16]  *********/
        /*********  NV_UCODE_ERROR_CODE_FWSECLIC_REG1_UGPU_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(6)[9:0]       *********/
        NV_FWSECLIC_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                      0x001,
        NV_FWSECLIC_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                                0x002,
        NV_FWSECLIC_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                                0x003,
        NV_FWSECLIC_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                      0x004,
        NV_FWSECLIC_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                                0x005,
        NV_FWSECLIC_ERR_IMEM_TO_DMEM_COPY_INVALID_PARA =                                                0x006,
        NV_FWSECLIC_ERR_FR_CNTR_PWRCLK_FREQ =                                                           0x007,
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                   0x008,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =             0x009,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_TIMEOUT =                       0x00A,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                  0x00B,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                0x00C,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =               0x00D,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT =                    0x00E,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x00F,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_TIMEOUT =                        0x010,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_REQUEST_FAIL =                   0x011,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_NOT_AVAILABLE =                               0x012,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =              0x013,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =             0x014,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                 0x015,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =           0x016,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                     0x017,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                0x018,
        NV_FWSECLIC_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_ERROR =                                 0x019,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                 0x01A,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =           0x01B,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                     0x01C,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                0x01D,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_ERROR =                                 0x01E,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =              0x01F,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =             0x020,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =            0x021,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =           0x022,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                0x023,
        NV_FWSECLIC_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =               0x024,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        NV_FWSECLIC_ERR_CODE_CMD_UNSUPPORTED_GPU =                                                      0x025,
        NV_FWSECLIC_ERR_CODE_CMD_UNSUPPORTED_COMMAND =                                                  0x026,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_DEVID_FAIL =                                              0x027,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_CERT_NOT_FOUND =                                          0x028,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_CERT_PARSE_FAIL =                                         0x029,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_CERT_VERIFY_FAIL =                                        0x02A,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_HAT_FAIL =                                                0x02B,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_BIOS_SIG_FAIL =                                           0x02C,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_HULK_INIT_FAIL =                                          0x02D,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_HULK_KA_NOT_FOUND =                                       0x02E,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_HULK_TYPE_INVALID =                                       0x02F,
        NV_FWSECLIC_ERR_CODE_CMD_VBIOS_VERIFY_HULK_SIG_INVALID =                                        0x030,
        NV_FWSECLIC_ERR_CODE_CERT_UNKNOWN_ERROR =                                                       0x031,
        NV_FWSECLIC_ERR_CODE_CERT_EXT_NOT_FOUND =                                                       0x032,
        NV_FWSECLIC_ERR_CODE_CERT_EXT_NO_SUB_STRUCT_FOUND =                                             0x033,
        NV_FWSECLIC_ERR_CODE_CERT_UNSUPPORTED_VERSION =                                                 0x034,
        NV_FWSECLIC_ERR_CODE_CERT_NO_EXTENSION_EXIST =                                                  0x035,
        NV_FWSECLIC_ERR_CODE_CERT_T7QV1_PAYLOAD_SIZE_ERROR =                                            0x036,
        NV_FWSECLIC_ERR_CODE_CERT_T7_SW_FEATURE_PAYLOAD_SIZE_ERROR =                                    0x037,
        NV_FWSECLIC_ERR_CODE_CERT_T7_UNSUPPORTED_HW_STRUCT_VERSION =                                    0x038,
        NV_FWSECLIC_ERR_CODE_CERT_T7_EXTENSIONS_NUM_EXCEED_LIMIT =                                      0x039,
        NV_FWSECLIC_ERR_CODE_CERT_UGPU_PERSONALITY_MIS_MATCH =                                          0x03A,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_ECID_MISMATCH =                                                  0x03B,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_ECID_ENCODING_UNKNOWN =                                          0x03C,
        NV_FWSECLIC_ERR_CODE_ECID_ENCODING_ALGO_UNKNOWN =                                               0x03D,
        NV_FWSECLIC_ERR_CODE_CERT_T7_REG_OVERRIDE_TYPE_UNKNOWN =                                        0x03E,
        NV_FWSECLIC_ERR_CODE_DERIVED_KEY_TYPE_INVALID =                                                 0x03F,
        NV_FWSECLIC_ERR_CODE_UCODE_NOT_IN_HS_MODE =                                                     0x040,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_DEVID_MISMATCH =                                                 0x041,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_NO_ID_MATCH_FOUND =                                              0x042,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_DATA_BUFFER_TOO_SMALL =                                          0x043,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_INFOROM_NOT_FOUND =                                              0x044,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_INFOROM_UL_GLOB_NOT_FOUND =                                      0x045,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_INFOROM_HLK_OBJ_NOT_VALID =                                      0x046,
        NV_FWSECLIC_ERR_CODE_UGPU_PROCESSING_FAILED_INVALID_ULF_OBJECT =                                0x047,
        NV_FWSECLIC_ERR_CODE_UGPU_PROCESSING_FAILED_INVALID_UPR_OBJECT =                                0x048,
        NV_FWSECLIC_ERR_CODE_FWSECLIC_PCI_EXP_ROM_NOT_FOUND =                                           0x049,
        NV_FWSECLIC_ERR_CODE_VERIFY_ENG_HULK_3AES_SIG_MISMATCH_WITH_GPU_FUSE =                          0x04A,
        NV_FWSECLIC_ERR_CODE_VERIFY_ENG_HULK_NO_3AES_SIG =                                              0x04B,
        NV_FWSECLIC_ERR_CODE_DEVID_MATCH_LIST_DEVID_MATCH_FAILED =                                      0x04C,
        NV_FWSECLIC_ERR_CODE_VERIFY_LICENSE_UGPU_SIG_INVALID =                                          0x04D,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_OPCODE_UNDEFINED =                                               0x04E,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_REG_READ_BACK_VERIFY_MISMATCH =                                  0x04F,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_REG_RMW_RBV_READ_BACK_VERIFY_MISMATCH =                          0x050,
        NV_FWSECLIC_ERR_CODE_HULK_INST_IN_SYS_VERIFICATION_FAILED =                                     0x051,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_STRICT_ID_DEVID_MISMATCH =                                       0x052,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_STRICT_ID_ECID_MISMATCH =                                        0x053,
        NV_FWSECLIC_ERR_CODE_PRI_TRANSACTION_ERROR =                                                    0x054,
        NV_FWSECLIC_ERR_CODE_IMEM_TO_DMEM_COPY_INVALID_PARA =                                           0x055,
        NV_FWSECLIC_ERR_CODE_CERT20_INTBLK_VDPA_HEADER_INVALID =                                        0x056,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_NOT_FINALIZED =                                                0x057,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_SIG_INVALID =                                                  0x058,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_ENTRY_NOT_FOUND =                                              0x059,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_CERT_INTBLK_MISMATCH =                                         0x05A,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_ENTRY_FOUND_DATA_MISMATCH =                                    0x05B,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_DATA_INVALID =                                                 0x05C,
        NV_FWSECLIC_ERR_CODE_CERT20_VDPA_FLASH_SIZE_LARGER_THAN_EXPECTED =                              0x05D,
        NV_FWSECLIC_ERR_CODE_CERT20_INTBLK_VDPA_BLOCK_OVERSIZE =                                        0x05E,
        NV_FWSECLIC_ERR_CODE_CERT21_FMT_HAT_ENTRY_NUMBER_INVALID =                                      0x05F,
        NV_FWSECLIC_ERR_CODE_CERT21_FMT_HAT_ENTRY_FOMMATTER_TOO_LONG =                                  0x060,
        NV_FWSECLIC_ERR_CODE_CERT21_FMT_FORMATTER_DATA_BLOCK_OVER_SIZE =                                0x061,
        NV_FWSECLIC_ERR_CODE_CERT21_FMT_UNEXPECTED_FORMATTER_TYPE =                                     0x062,
        NV_FWSECLIC_ERR_CODE_CERT21_FMT_EXCEED_FORMATTER_LENGTH =                                       0x063,
        NV_FWSECLIC_ERR_CODE_CERT21_CERT_VERSION_UNEXPECTED =                                           0x064,
        NV_FWSECLIC_ERR_CODE_CERT21_FRTS_DEVINIT_NOT_COMPLETED =                                        0x065,
        NV_FWSECLIC_ERR_CODE_CERT21_FRTS_SECURE_INPUT_STRUCT_VERSION_UNEXPECTED =                       0x066,
        NV_FWSECLIC_ERR_CODE_CERT21_FRTS_DMA_UNEXPECTED_MEDIA_TYPE =                                    0x067,
        NV_FWSECLIC_ERR_CODE_UDE_WAIT_FOR_COMPLETION_TIMEOUT =                                          0x068,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_UCODE_NOT_EXECUTING_ON_SEC2 =                                    0x069,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_SCRUBBER_BIN_NOT_COMPLETED_ON_VPR_SKU =                          0x06A,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_UDE_NOT_COMPLETED_ON_NON_VPR_SKU =                               0x06B,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_ACR_BIN_LOADED =                                                 0x06C,
        NV_FWSECLIC_ERR_CODE_CERT_HULK_UNSUPPORTED_VERSION =                                            0x06D,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_INVALID_INCMD_STRUCT =                                          0x06E,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_INVALID_MEDIA_TYPE =                                            0x06F,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_INTBLK_BUFFER_SIZE_OVERFLOW =                                  0x070,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_INTBLK_ENTRIES_NUMBER_OVERLIMIT =                              0x071,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_INTBLK_ENTRIES_INVALID_ENTRY_TYPE =                            0x072,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE =                                        0x073,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_UNEXPECTED_PCI_CODE_TYPE =                                     0x074,
        NV_FWSECLIC_ERR_CODE_BOOTLOADER_FALCON_INVALID =                                                0x075,
        NV_FWSECLIC_ERR_CODE_BOOTLOADER_UCODE_HASH_MISMATCH =                                           0x076,
        NV_FWSECLIC_ERR_CODE_BOOTLOADER_INTERFACE_HASH_MISMATCH =                                       0x077,
        NV_FWSECLIC_ERR_CODE_BOOTLOADER_INTERFACE_NOT_FOUND =                                           0x078,
        NV_FWSECLIC_ERR_CODE_MMU_WPR_UNALIGNED =                                                        0x079,
        NV_FWSECLIC_ERR_CODE_FALCON_LOADER_BUFFER_READ_UNDERFLOW =                                      0x07A,
        NV_FWSECLIC_ERR_CODE_FALCON_LS_SETUP_FAILED =                                                   0x07B,
        NV_FWSECLIC_ERR_CODE_FALCON_LOADER_INVALID_UCODE_DESCRIPTOR_INFO =                              0x07C,
        NV_FWSECLIC_ERR_CODE_FALCON_LOADER_INVALID_INTERFACE_DESCRIPTOR_INFO =                          0x07D,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_GPU_IN_GC6_EXIT =                                               0x07E,
        NV_FWSECLIC_ERR_CODE_FRTS_FW_IMAGE_EXCEEDING_MEDIA_BOUNDARY =                                   0x07F,
        NV_FWSECLIC_ERR_CODE_FALCON_LS_SETUP_UNEXPECTED_FALCON_STATE =                                  0x080,
        NV_FWSECLIC_ERR_CODE_HOLDOFF_CAUSED_EARLY_EXIT =                                                0x081,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURES_SIZE_CHECK_FAILED =                         0x082,
        NV_FWSECLIC_ERR_CODE_CERT22_CERT_VERSION_UNEXPECTED =                                           0x083,
        NV_FWSECLIC_ERR_CODE_BCRT2X_METADATA_HEADER_OVERFLOW =                                          0x084,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIG_STRUCT_SIZE_CHECK_FAILED =                         0x085,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_ACTIVE_ZONE_NUMBER_OVERLIMIT =                         0x086,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_NORMAL_ENTRIES_NUMBER_OVERLIMIT =                              0x087,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIG_ZONE_NUM_INVALID =                                 0x088,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIG_ALGO_INVALID =                                     0x089,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_BUILT_IN_SEC_ZONE_MISSING =                            0x08A,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIG_NOT_FOUND =                                        0x08B,
        NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURE_INVALID =                                    0x08C,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH =                                   0x08D,
        NV_FWSECLIC_ERR_CODE_BCRT2X_CERT_CONTROL_HEADER_OVERFLOW =                                      0x08E,
        NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_UNEXPECTED_CODE_TYPE =                                         0x08F,
        NV_FWSECLIC_ERR_CODE_BCRT2X_MAX_SECURITYZONE_REACHED =                                          0x090,
        NV_FWSECLIC_ERR_CODE_CERT_TYPE_UNSUPPORTED =                                                    0x091,
        NV_FWSECLIC_ERR_CODE_BIOS_CERT_SIZE_UNSUPPORTED =                                               0x092,
        NV_FWSECLIC_ERR_CODE_LICENSE_SIZE_UNSUPPORTED =                                                 0x093,
        NV_FWSECLIC_ERR_CODE_INPUT_CERT_PTR_NULL =                                                      0x094,
        NV_FWSECLIC_ERR_CODE_CERT_NO_EXTENSIONS_PRESENT =                                               0x095,
        NV_FWSECLIC_ERR_CODE_FRTS_INPUT_DESC_VERSION_SIZE_MISMATCH =                                    0x096,
        NV_FWSECLIC_ERR_CODE_FRTS_INPUT_DESC_MEDIATYPE_MISMATCH =                                       0x097,
        NV_FWSECLIC_ERR_CODE_FRTS_INPUT_DESC_GFWIMAGESIZE_MISMATCH =                                    0x098,
        NV_FWSECLIC_ERR_CODE_FRTS_INPUT_DESC_GFWOFFSETINEEPROM_MISMATCH =                               0x099,
        NV_FWSECLIC_ERR_CODE_FRTS_OUTPUT_DESC_VERSION_SIZE_MISMATCH =                                   0x09A,
        NV_FWSECLIC_ERR_CODE_FRTS_OUTPUT_DESC_MEDIATYPE_MISMATCH =                                      0x09B,
        NV_FWSECLIC_ERR_CODE_FRTS_OUTPUT_DESC_REGIONSIZE_MISMATCH =                                     0x09C,
        NV_FWSECLIC_ERR_CODE_FRTS_SECUREBOOT_NOT_COMPLETED =                                            0x09D,
        NV_FWSECLIC_ERR_CODE_INVALID_PREOSCTRLIFACE_VERSION =                                           0x09E,
        NV_FWSECLIC_ERR_CODE_INVALID_PREOSCTRLIFACE_SIZE =                                              0x09F,
        NV_FWSECLIC_ERR_CODE_INVALID_INFOROMFEATSIFACE_VERSION =                                        0x0A0,
        NV_FWSECLIC_ERR_CODE_INVALID_INFOROMFEATSIFACE_SIZE =                                           0x0A1,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_INVALID_DMEMMAP_VERSION =                                       0x0A2,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_INVALID_DMEMMAP_SIGNATURE =                                     0x0A3,
        NV_FWSECLIC_ERR_CODE_SECUREBOOT_INVALID_DMEMMAP_SIZE =                                          0x0A4,

        /*********  Values 0x200 to 0x3FF are reserved for Shared functions error codes.              *********/
        /*********  These values will be written to their corresponding ucode error code.               *********/
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_COLD_BOOT_GC6_UDE_EXECUTION_MUTEX_STATUS_INVALID_POINTER =       0x200,
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_COLD_BOOT_GC6_UDE_EXECUTION_MUTEX_ID_NOT_AVAIL =                 0x201,
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_COLD_BOOT_GC6_UDE_EXECUTION_MUTEX_ACQUIRE_FAIL =                 0x202,
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                         0x203,
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                                   0x204,
        NV_UCODE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                                   0x205,
        NV_UCODE_ERR_BRSS_READ_IDENTIFIER_CHECK_FAIL =                                                  0x206,
        NV_UCODE_ERR_BRSS_READ_CHECKSUM_CHECK_FAIL =                                                    0x207,
        NV_UCODE_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                         0x208,
        NV_UCODE_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                                   0x209,
        NV_UCODE_ERR_SEC2MUTEX_RELEASE_COLD_BOOT_GC6_UDE_EXECUTION_MUTEX_STATUS_INVALID_POINTER =       0x20A,
        NV_UCODE_ERR_SEC2MUTEX_RELEASE_COLD_BOOT_GC6_UDE_EXECUTION_MUTEX_RELEASE_FAIL =                 0x20B,
        NV_UCODE_ERR_VERIFY_SECURE_DATA_GENERIC_HEADER_NOT_FOUND =                                      0x20C,
        NV_UCODE_ERR_VERIFY_SECURE_DATA_IMEM_TO_DMEM_COPY_INVALID_PARA =                                0x20D,
        NV_UCODE_ERR_VERIFY_SECURE_DATA_DERIVE_SEC_DATA_KEY_HELPER_AESECB_NOT_IN_HSMODE =               0x20E,
        NV_UCODE_ERR_VERIFY_SECURE_DATA_COMPUTE_SEC_DATA_SIGNATURE_HELPER_AESECB_NOT_IN_HSMODE =        0x20F,
        NV_UCODE_ERR_VERIFY_SECURE_DATA_SIGNATURE_INVALID =                                             0x210,
        NV_UCODE_ERR_UDE_GC6_EXECUTION_ALREADY_DONE =                                                   0x211,
        NV_UCODE_ERR_SWITCHPWRSYSCLKXTAL16x_PLL_WAIT_TIMEOUT =                                          0x212,
        NV_UCODE_ERR_PRIV_SEC_NOT_ENABLED =                                                             0x213,
        NV_UCODE_ERR_BRSS_WRITE_BRSS_IDENTIFIER_MISMATCH =                                              0x214,
        NV_UCODE_ERR_UCODE_VALIDATION_FAILURE =                                                         0x215,
        NV_UCODE_ERR_CHIP_ID_INVALID =                                                                  0x216,
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =              0x217,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =        0x218,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_READ_GETDATA_TIMEOUT =                  0x219,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =             0x21A,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =           0x21B,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =          0x21C,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXID_READ_SENDREQUEST_TIMEOUT =               0x21D,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =         0x21E,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXID_READ_GETDATA_TIMEOUT =                   0x21F,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXID_READ_GETDATA_REQUEST_FAIL =              0x220,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXID_NOT_AVAILABLE =                          0x221,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =         0x222,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =        0x223,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =            0x224,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =      0x225,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                0x226,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =           0x227,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_UDE_EXEC_COMPLETE_MUTEX_ACQUIRE_ERROR =                            0x228,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =            0x229,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =      0x22A,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                0x22B,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =           0x22C,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEX_RELEASE_ERROR =                            0x22D,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =         0x22E,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =        0x22F,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =       0x230,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =      0x231,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =           0x232,
        NV_UCODE_ERR_SEMUTEX_RELEASE_UDE_EXEC_COMPLETE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =          0x233,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites  */
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                    0x234,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x235,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_READ_GETDATA_TIMEOUT =                        0x236,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                   0x237,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x238,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x239,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXID_READ_SENDREQUEST_TIMEOUT =                     0x23A,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =               0x23B,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXID_READ_GETDATA_TIMEOUT =                         0x23C,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXID_READ_GETDATA_REQUEST_FAIL =                    0x23D,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXID_NOT_AVAILABLE =                                0x23E,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x23F,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x240,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x241,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x242,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x243,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x244,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_WPR_SCRATCH_MUTEX_ACQUIRE_ERROR =                                  0x245,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x246,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x247,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x248,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x249,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEX_RELEASE_ERROR =                                  0x24A,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x24B,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x24C,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =             0x24D,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =            0x24E,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x24F,
        NV_UCODE_ERR_SEMUTEX_RELEASE_WPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x250,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                      0x251,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =                0x252,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_TIMEOUT =                          0x253,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                     0x254,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                   0x255,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                  0x256,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT =                       0x257,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =                 0x258,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_TIMEOUT =                           0x259,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_REQUEST_FAIL =                      0x25A,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_NOT_AVAILABLE =                                  0x25B,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x25C,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =                0x25D,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                    0x25E,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x25F,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                        0x260,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                   0x261,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_ERROR =                                    0x262,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                    0x263,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x264,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                        0x265,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                   0x266,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_ERROR =                                    0x267,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x268,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =                0x269,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x26A,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =              0x26B,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                   0x26C,
        NV_UCODE_ERR_SEMUTEX_RELEASE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                  0x26D,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        NV_UCODE_ERR_GFWIMAGE_READ_INVALID_MEDIA_TYPE =                                                 0x26E,
        NV_UCODE_ERR_GFWIMAGE_READ_DMA_INVALID_SOURCE_TYPE =                                            0x26F,
        NV_UCODE_ERR_GFWIMAGE_READ_DMA_DMEM_OFFSET_NOT_ALIGNED =                                        0x270,
        NV_UCODE_ERR_GFWIMAGE_READ_INVALID_EEPROM_BASE_OFFSET =                                         0x271,
        NV_UCODE_ERR_GFWIMAGE_READ_DMA_INVALID_DMA_DIRECTION =                                          0x272,
        NV_UCODE_ERR_CODE_FALCON_INVALID =                                                              0x273,
        NV_UCODE_ERR_GP_BUFFER_MAX_NUMBER_BUFFER_EXCEED =                                               0x274,
        NV_UCODE_ERR_GP_BUFFER_ALLOCATION_INVALID_SIZE =                                                0x275,
        NV_UCODE_ERR_GP_BUFFER_ALLOCATION_FAILED =                                                      0x276,
        NV_UCODE_ERR_GP_BUFFER_ALLOCATION_NUMBER_NOT_SUPPORTED =                                        0x277,
        NV_UCODE_ERR_GP_BUFFER_FREE_POINTER_NOT_FOUND =                                                 0x278,
        NV_UCODE_ERR_GP_BUFFER_FREE_BUFFER_MAX_NUMBER_EXCEED =                                          0x279,
        NV_UCODE_ERR_GP_BUFFER_FREE_INVALID_USAGE_MASK       =                                          0x27A,
        NV_UCODE_ERR_GP_BUFFER_TAKE_NUMBER_NOT_SUPPORTED     =                                          0x27B,
        NV_UCODE_ERR_GP_BUFFER_TAKE_FAILED                   =                                          0x27C,
        NV_UCODE_ERR_GP_BUFFER_ALLOCATION_TOTAL_SIZE_MISMATCH =                                         0x27D,
        NV_UCODE_ERR_GP_BUFFER_TAKE_TOTAL_SIZE_MISMATCH       =                                         0x27E,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INVALID_FW_IMAGE =                                             0x27F,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INVALID_IFR_IMAGE =                                            0x280,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_IFR_INVALID_SIZE =                                             0x281,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INVALID_EXTIMG_DATA =                                          0x282,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INVALID_DATA_STRUCT_SIGN =                                     0x283,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INVALID_ROM_SIGN =                                             0x284,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_CERT_BLOCK_NOT_PRESENT =                                       0x285,
        NV_UCODE_ERR_CODE_GFWIMAGEPARSER_INFOROM_BLOCK_NOT_PRESENT =                                    0x286,
        NV_UCODE_ERR_CODE_DMA_DEST_OFFSET_UNALIGNED =                                                   0x287,
        NV_UCODE_ERR_INVALID_UCODE_REVISION =                                                           0x288,
        NV_UCODE_ERR_INVALID_FALCON_REV =                                                               0x289,
        NV_UCODE_ERR_UNEXPECTED_FALCON_ENGID =                                                          0x28A,
        NV_UCODE_ERR_UNCORRECTABLE_ERROR_IN_FUSE_BLOCK =                                                0x28B,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                    0x28C,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x28D,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_READ_GETDATA_TIMEOUT =                        0x28E,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                   0x28F,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x290,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x291,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXID_READ_SENDREQUEST_TIMEOUT =                     0x292,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =               0x293,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXID_READ_GETDATA_TIMEOUT =                         0x294,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXID_READ_GETDATA_REQUEST_FAIL =                    0x295,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXID_NOT_AVAILABLE =                                0x296,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x297,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x298,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x299,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x29A,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x29B,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x29C,
        NV_UCODE_ERR_SEMUTEX_ACQUIRE_HW_SCRUBBER_MUTEX_ACQUIRE_ERROR =                                  0x29D,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x29E,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x29F,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x2A0,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x2A1,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEX_RELEASE_ERROR =                                  0x2A2,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x2A3,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x2A4,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =             0x2A5,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =            0x2A6,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x2A7,
        NV_UCODE_ERR_SEMUTEX_RELEASE_HW_SCRUBBER_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x2A8,
        NV_UCODE_ERR_GP_BUFFER_FREE_POINTER_NULL =                                                      0x2A9,
        NV_UCODE_ERR_IFF_NOT_DONE =                                                                     0x2AA,


        /*********  Values 0x400 to 0x7FF are reserved for UDE-specific error codes.                    *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_ERROR_CODE_UDE_GC6_REG_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(12)[31:16]           *********/
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                           0x400,
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                                     0x401,
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                                     0x402,
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_VPR_SCRATCH_MUTEX_STATUS_INVALID_POINTER =                         0x403,
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_VPR_SCRATCH_MUTEX_ID_NOT_AVAIL =                                   0x404,
        NV_UDE_ERR_SEC2MUTEX_ACQUIRE_VPR_SCRATCH_MUTEX_ACQUIRE_FAIL =                                   0x405,
        NV_UDE_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                           0x406,
        NV_UDE_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                                     0x407,
        NV_UDE_ERR_SEC2MUTEX_RELEASE_VPR_SCRATCH_MUTEX_STATUS_INVALID_POINTER =                         0x408,
        NV_UDE_ERR_SEC2MUTEX_RELEASE_VPR_SCRATCH_MUTEX_RELEASE_FAIL =                                   0x409,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_HEADER_DATA_NOT_PRESENT =                            0x40A,
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =                     0x40B,
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_IMEM2DMEM_PARAMETER_INVALID =                        0x40C,
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =                 0x40D,
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =         0x40E,
        NV_UDE_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_SIGNATURE_DATA_TYPE_DEVINIT =                        0x40F,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_HEADER_DATA_NOT_PRESENT =                           0x410,
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =                    0x411,
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_IMEM2DMEM_PARAMETER_INVALID =                       0x412,
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =                0x413,
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =        0x414,
        NV_UDE_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_SIGNATURE_DATA_TYPE_DEVINIT =                       0x415,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        NV_UDE_ERR_UDE_VERSION_INVALID =                                                                0x416,
        NV_UDE_ERR_VBIOS_VERIF_COMPLETED_AND_FAILED =                                                   0x417,
        NV_UDE_ERR_FWSECLIC_DID_NOT_EXECUTE =                                                           0x418,
        NV_UDE_ERR_UCODE_DMEM_VERIFICATION_FAILED =                                                     0x419,
        NV_UDE_ERR_UNALIGNED_SCRIPT_HEADER_DATA =                                                       0x41A,
        NV_UDE_ERR_IFF_PROCESSING_ERROR =                                                               0x41B,
        NV_UDE_ERR_IFF_INVALID_RECORD =                                                                 0x41C,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_HEADER_DATA_NOT_PRESENT =                          0x41D,
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_HEADER_SIGNATURE_TYPE_MISMATCH =                   0x41E,
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_IMEM2DMEM_PARAMETER_INVALID =                      0x41F,
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =               0x420,
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =       0x421,
        NV_UDE_ERR_DEVINIT_AUTHENTICATE_DATA_PATCHER_SIGNATURE_DATA_TYPE_DEVINIT =                      0x422,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_DEVINIT_VALIDATE_PATCHER_SIGNATURE_INVALID_DATA =                                    0x423,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_HEADER_DATA_NOT_PRESENT =                                0x424,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_HEADER_SIGNATURE_TYPE_MISMATCH =                         0x425,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_DATA_SIZE_MISMATCH =                                     0x426,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_IMEM2DMEM_PARAMETER_INVALID =                            0x427,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =                     0x428,
        NV_UDE_ERR_DEVINIT_RESIGN_DATA_PATCHER_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =             0x429,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        NV_UDE_ERR_VPR_SCRUBBER_BINARY_HANDOFF_FAILURE =                                                0x42A,
        NV_UDE_ERR_DEVICE_ID_WITH_DEVINIT_SCRIPTS_MISMATCH =                                            0x42B,
        NV_UDE_ERR_DEVICE_ID_WITH_DEVINIT_TABLES_MISMATCH =                                             0x42C,
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                      0x42D,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =                0x42E,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_READ_GETDATA_TIMEOUT =                          0x42F,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                     0x430,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                   0x431,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                  0x432,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXID_READ_SENDREQUEST_TIMEOUT =                       0x433,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =                 0x434,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXID_READ_GETDATA_TIMEOUT =                           0x435,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXID_READ_GETDATA_REQUEST_FAIL =                      0x436,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXID_NOT_AVAILABLE =                                  0x437,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x438,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =                0x439,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                    0x43A,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x43B,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                        0x43C,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                   0x43D,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_SCRATCH_MUTEX_ACQUIRE_ERROR =                                    0x43E,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                    0x43F,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x440,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                        0x441,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                   0x442,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEX_RELEASE_ERROR =                                    0x443,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x444,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =                0x445,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x446,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =              0x447,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                   0x448,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_SCRATCH_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                  0x449,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                    0x44A,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =              0x44B,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_READ_GETDATA_TIMEOUT =                        0x44C,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                   0x44D,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x44E,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x44F,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT =                     0x450,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =               0x451,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXID_READ_GETDATA_TIMEOUT =                         0x452,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXID_READ_GETDATA_REQUEST_FAIL =                    0x453,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXID_NOT_AVAILABLE =                                0x454,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x455,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x456,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x457,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x458,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x459,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x45A,
        NV_UDE_ERR_SEMUTEX_ACQUIRE_VPR_WPR_WRITE_MUTEX_ACQUIRE_ERROR =                                  0x45B,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                  0x45C,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =            0x45D,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                      0x45E,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                 0x45F,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEX_RELEASE_ERROR =                                  0x460,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =               0x461,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =              0x462,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =             0x463,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =            0x464,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                 0x465,
        NV_UDE_ERR_SEMUTEX_RELEASE_VPR_WPR_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                0x466,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////

        /*********  Values 0x800 to 0xBFF are reserved for GC6-specific error codes.                    *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_ERROR_CODE_UDE_GC6_REG_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(12)[31:16]           *********/
        NV_GC6_ERR_ACR_BINARY_HANDOFF_FAIL =                                                            0x800,
        NV_GC6_ERR_GC6_EXECUTION_ALREADY_DONE =                                                         0x801,
        NV_GC6_ERR_UCODE_UNKNOWN_SW_VERSION =                                                           0x802,
        NV_GC6_ERR_UCODE_ERROR_PARITY_CHECK =                                                           0x803,
        NV_GC6_ERR_UCODE_GPU_NOT_IN_GC6_EXIT =                                                          0x804,
        NV_GC6_ERR_UNALIGNED_SCRIPT_HEADER_DATA =                                                       0x805,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_HEADER_DATA_NOT_PRESENT =                            0x806,
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =                     0x807,
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_IMEM2DMEM_PARAMETER_INVALID =                        0x808,
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =                 0x809,
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =         0x80A,
        NV_GC6_ERR_DEVINIT_TABLE_AUTHENTICATE_DATA_SIGNATURE_DATA_TYPE_DEVINIT =                        0x80B,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_HEADER_DATA_NOT_PRESENT =                           0x80C,
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =                    0x80D,
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_IMEM2DMEM_PARAMETER_INVALID =                       0x80E,
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =                0x80F,
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =        0x810,
        NV_GC6_ERR_DEVINIT_SCRIPT_AUTHENTICATE_DATA_SIGNATURE_DATA_TYPE_DEVINIT =                       0x811,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////

        /*********  Values 0xC00 to 0xFFF are reserved for Compaction-specific error codes.             *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_ERROR_CODE_COMPACTION_REG_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(0)[31:16]         *********/
        NV_COMPACTION_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                    0xC00,
        NV_COMPACTION_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                              0xC01,
        NV_COMPACTION_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                              0xC02,
        NV_COMPACTION_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                    0xC03,
        NV_COMPACTION_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                              0xC04,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_HEADER_DATA_NOT_PRESENT =                    0xC05,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =             0xC06,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_IMEM2DMEM_PARAMETER_INVALID =                0xC07,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =         0xC08,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE = 0xC09,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_AUTHENTICATE_DATA_SIGNATURE_DATA_TYPE_DEVINIT =                0xC0A,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_HEADER_DATA_NOT_PRESENT =                          0xC0B,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_HEADER_SIGNATURE_TYPE_MISMATCH =                   0xC0C,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_DATA_SIZE_MISMATCH =                               0xC0D,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_IMEM2DMEM_PARAMETER_INVALID =                      0xC0E,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_DERIVEHWKEY_DOAESECB_NOT_IN_HSMODE =               0xC0F,
        NV_COMPACTION_ERR_COMPACT_SCRIPT_RESIGN_DATA_COMPUTEAESSIGNATURE_DOAESECB_NOT_IN_HSMODE =       0xC10,
        NV_COMPACTION_ERR_DEVICE_ID_WITH_DEVINIT_SCRIPTS_MISMATCH =                                     0xC11,
        NV_COMPACTION_ERR_UDE_NOT_EXECUTED =                                                            0xC12,
		NV_COMPACTION_ERR_REGISTERSAVERESTORE_INVALID_OPCODE =                                          0xC13,
		NV_COMPACTION_ERR_REGISTERSAVERESTORE_INVALID_REITERATE_COUNT =                                 0xC14,

        /*********  Values 0x1000 to 0x13FF are reserved for HULK specific error codes.                 *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_POST_CODE_HULK_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(5)[9:0]                      *********/
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =                       0x1000,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =                 0x1001,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_TIMEOUT =                           0x1002,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =                      0x1003,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =                    0x1004,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =                   0x1005,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT =                        0x1006,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =                  0x1007,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_TIMEOUT =                            0x1008,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_READ_GETDATA_REQUEST_FAIL =                       0x1009,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXID_NOT_AVAILABLE =                                   0x100A,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =                  0x100B,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =                 0x100C,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =                     0x100D,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =               0x100E,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =                         0x100F,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =                    0x1010,
        NV_HULK_ERR_SEMUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_ERROR =                                     0x1011,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        NV_HULK_INVALID_COMMAND =                                                                       0x1012,

        /*********  Values 0x1400 to 0x17FF are reserved for Bootloader-specific error codes.           *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_ERROR_CODE_BOOTLOADER_REG_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(14)[15:0]         *********/

        /*********  Values 0x1800 to 0x1BFF are reserved for PREOS Switcher-specific error codes.       *********/
        /*********  These values are will be written to the following register:                         *********/
        /*********  NV_UCODE_ERROR_CODE_PREOS_REG_ERR_CODE(NV_PBUS_VBIOS_SCRATCH(1)[31:16]              *********/
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                         0x1800,
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                                   0x1801,
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                                   0x1802,
        NV_PREOS_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =                         0x1803,
        NV_PREOS_ERR_SEC2MUTEX_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                                   0x1804,
        NV_PREOS_ERR_SEC2MUTEX_EXIT_POINT_RELEASE_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =              0x1805,
        NV_PREOS_ERR_SEC2MUTEX_EXIT_POINT_RELEASE_BSI_WRITE_MUTEX_RELEASE_FAIL =                        0x1806,
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEX_STATUS_INVALID_POINTER =              0x1807,
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEX_ID_NOT_AVAIL =                        0x1808,
        NV_PREOS_ERR_SEC2MUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEX_ACQUIRE_FAIL =                        0x1809,
        NV_PREOS_ERR_DEVICE_ID_MISMATCH =                                                               0x180A,
        NV_PREOS_ERR_UCODE_VALIDATION_REVLOCK_ID_MISMATCH =                                             0x180B,
        NV_PREOS_ERR_UCODE_VALIDATION_CHIP_ID_INVALID =                                                 0x180C,
        NV_PREOS_ERR_FR_CNTR_PWRCLK_FREQ =                                                              0x180D,
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT =           0x180E,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_READ_SENDREQUEST_TIMEOUT_DUMMY =     0x180F,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_READ_GETDATA_TIMEOUT =               0x1810,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_READ_GETDATA_REQUEST_FAIL =          0x1811,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =        0x1812,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =       0x1813,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT =            0x1814,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXID_READ_SENDREQUEST_TIMEOUT_DUMMY =      0x1815,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXID_READ_GETDATA_TIMEOUT =                0x1816,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXID_READ_GETDATA_REQUEST_FAIL =           0x1817,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXID_NOT_AVAILABLE =                       0x1818,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =      0x1819,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =     0x181A,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =         0x181B,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =   0x181C,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =             0x181D,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =        0x181E,
        NV_PREOS_ERR_SEMUTEX_ACQUIRE_EXIT_POINT_BSI_WRITE_MUTEX_ACQUIRE_ERROR =                         0x181F,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////
        /* These enums are populated by helper function. Any changes here might require updates to call sites. */
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT =         0x1820,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_SENDREQUEST_TIMEOUT_DUMMY =   0x1821,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_TIMEOUT =             0x1822,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_READ_GETDATA_REQUEST_FAIL =        0x1823,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEX_RELEASE_ERROR =                         0x1824,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_CHANNEL_EMPTY =      0x1825,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXMUTEX_WRITE_TIMEOUT_WRITE_COMPLETE =     0x1826,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_CHANNEL_EMPTY =    0x1827,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXRELEASE_WRITE_TIMEOUT_WRITE_COMPLETE =   0x1828,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_CHANNEL_EMPTY =        0x1829,
        NV_PREOS_ERR_SEMUTEX_RELEASE_EXIT_POINT_BSI_WRITE_MUTEXPLM_WRITE_TIMEOUT_WRITE_COMPLETE =       0x182A,
        ////////////////////////////////////////////////////////////////////////////////////////////////////////

        /*********  Values 0x1C00 to 0x1FFF are reserved for PREOS fanctrl-specific error codes.        *********/
        /*********  These values are will be written to the same register as PREOS.                     *********/

        /*********  Values 0x2000 to 0x23FF are reserved for PREOS oobmon-specific error codes.         *********/
        /*********  These values are will be written to the same register as PREOS.                     *********/

        /*********  Values 0x2400 to 0x27FF are reserved for PREOS dpiim-specific error codes.          *********/
        /*********  These values are will be written to the same register as PREOS.                     *********/

        /*********  Values 0x2800 to 0x2BFF are reserved for PREOS Brightness-specific error codes.     *********/
        /*********  These values are will be written to the same register as PREOS.                     *********/

        /*********  Values 0x2C00 to 0x2FFF are reserved for fbFalcon running FRTS                      *********/
        /*********  These values are will be written to NV_UCODE_POST_CODE_FBFALCON_FRTS_REG11,         *********/
        /*********   NV_UCODE_POST_CODE_FBFALCON_FRTS_ERR_CODE  15:0                                    *********/
        NV_FBFALCON_FRTS_ERR_MEMORY_INFORMATION_TABLE_NOT_FOUND =                                       0x2C00,
        NV_FBFALCON_FRTS_ERR_MEMORY_INFORMATION_TABLE_WRONG_VERSION =                                   0x2C01,
        NV_FBFALCON_FRTS_ERR_MEMORY_TRAINING_TABLE_NOT_FOUND =                                          0x2C02,
        NV_FBFALCON_FRTS_ERR_MEMORY_TRAINING_TABLE_WRONG_VERSION =                                      0x2C03,
        NV_FBFALCON_FRTS_ERR_MEMORY_TRAINING_PATTERN_TABLE_NOT_FOUND =                                  0x2C04,
        NV_FBFALCON_FRTS_ERR_MEMORY_TRAINING_PATTERN_TABLE_WRONG_VERSION =                              0x2C05,

}NV_UCODE_UNIFIED_ERROR_TYPE;

/***************************************************************************************************************
*
*     footnote code definitions
*
*     Note1:  Footnote code is used to annotate error code.
*            Different error code could have footnode code with same value.
*            Combining error code, feature code and footnote code will form an unique value to present an unique error case.
*
*     Note2: Footnote code label format:
*            NV_[uCode Name]_FOOTNOTE_[Error Code label without NV_[uCode]_ERR_CODE prefix]_[footnote code fields]
*            For example:  a fwseclic footnote code field to store the iteration informaiton for error code NV_FWSECLIC_ERR_CODE_CERT_HULK_REG_READ_BACK_VERIFY_MISMATCH,
*                Its label should be:   NV_FWSECLIC_FOOTNOTE_CERT_HULK_REG_READ_BACK_VERIFY_MISMATCH_ITERATION
*    Note3:  Multiple error codes can share one footnote code define. to avoid a very long footnot code name,
*            you can mention the error codes in footnote code common,  and only choose one error code to be used in footnote code name.
*
*****************************************************************************************************************/

//
//  footnote code for below error code:
//      NV_UCODE_ERR_GP_BUFFER_ALLOCATION_FAILED
//      NV_UCODE_ERR_GP_BUFFER_ALLOCATION_NUMBER_NOT_SUPPORTED
//      NV_UCODE_ERR_GP_BUFFER_ALLOCATION_INVALID_SIZE
//      NV_UCODE_ERR_GP_BUFFER_ALLOCATION_TOTAL_SIZE_MISMATCH
//
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_VV
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_RM_HULK_INST1                                  1
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_VV_INST1                                      10
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_VV_INST2                                      11
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_VV_INST3                                      12
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_FRTS_INST1                                    30
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_VDPA_INST1                                    60
#define NV_UCODE_FOOTNOTE_GP_BUFFER_ALLOCATION_FAILED_SOURCE_INFOROM_INST1                                 90

//
//  footnote code for below error code:
//      NV_UCODE_ERR_GP_BUFFER_TAKE_FAILED
//      NV_UCODE_ERR_GP_BUFFER_TAKE_NUMBER_NOT_SUPPORTED
//
#define NV_UCODE_FOOTNOTE_GP_BUFFER_TAKE_FAILED_VV
#define NV_UCODE_FOOTNOTE_GP_BUFFER_TAKE_FAILED_SOURCE_RM_HULK_INST1                                        1
#define NV_UCODE_FOOTNOTE_GP_BUFFER_TAKE_FAILED_SOURCE_FRTS_INST1                                          30
#define NV_UCODE_FOOTNOTE_GP_BUFFER_TAKE_FAILED_SOURCE_FRTS_INST2                                          31
#define NV_UCODE_FOOTNOTE_GP_BUFFER_TAKE_FAILED_SOURCE_INFOROM_INST1                                       60


//  footnote code for below error code:
//      NV_UCODE_ERR_GP_BUFFER_FREE_INVALID_USAGE_MASK
//      NV_UCODE_ERR_GP_BUFFER_FREE_BUFFER_MAX_NUMBER_EXCEED
//      NV_UCODE_ERR_GP_BUFFER_FREE_POINTER_NOT_FOUND
#define NV_UCODE_FOOTNOTE_GP_BUFFER_FREE_INVALID_USAGE_MASK_SOURCE_VV_INST1                                  1
#define NV_UCODE_FOOTNOTE_GP_BUFFER_FREE_INVALID_USAGE_MASK_SOURCE_FRTS_INST1                               20
#define NV_UCODE_FOOTNOTE_GP_BUFFER_FREE_INVALID_USAGE_MASK_SOURCE_HULK_INST1                               40
#define NV_UCODE_FOOTNOTE_GP_BUFFER_FREE_INVALID_USAGE_MASK_SOURCE_VDPA_INST1                               60

//  footnote for below error code:
//      NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE
//
#define NV_FWSECLIC_FOOTNOTE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE_FUNC                                        7:0  // This field hold tbe defines for the function where the error occur
#define NV_FWSECLIC_FOOTNOTE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE_FUNC_vdpaFixupEntries                        1
#define NV_FWSECLIC_FOOTNOTE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE_FUNC_vdpaGetEntryByDirtID                    2
#define NV_FWSECLIC_FOOTNOTE_BCRT2X_VDPA_UNEXPECTED_MAJOR_TYPE_ITERATION                                  16:8  // This field hold the iteration during VDPA entries walk through

//  footnote for below error code:
//      NV_FWSECLIC_ERR_CODE_CERT_NO_EXTENSION_EXIST
//      NV_FWSECLIC_ERR_CODE_CERT_EXT_NOT_FOUND
//
#define NV_FWSECLIC_FOOTNOTE_BCRT2X_CERT_EXT_NOT_FOUND_INST1                                                 1   // this instance is used to preparing vv command output struct for Vendor Name

//  footnote for below error code:
// NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_BUILT_IN_SEC_ZONE_MISSING
// NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURE_INVALID
// NV_UCODE_ERR_CODE_BCRT2X_SECURITYZONE_SIG_NOT_FOUND
// NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_BUILT_IN_SEC_ZONE_MISSING
// NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIGNATURE_INVALID
// NV_FWSECLIC_ERR_CODE_BCRT2X_SECURITYZONE_SIG_NOT_FOUND
#define NV_UCODE_FOOTNOTE_BCRT2X_SECURITYZONE_SIGNATURE_INVALID_SEC_ZONE                                     7:0 // This field holds the security zone number for its error code

//  footnote for below error code:
//    NV_UCODE_ERR_CODE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH
//    NV_FWSECLIC_ERR_CODE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH
#define NV_UCODE_FOOTNOTE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH_VDPA_MAJOR_TYPE                             7:0  // This field holds the Major Type of the failed VDPA entry
#define NV_UCODE_FOOTNOTE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH_VDPA_MINOR_TYPE                            15:8  // This field holds the Minor Type of the failed VDPA entry
#define NV_UCODE_FOOTNOTE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH_VDPA_USAGE                                 23:16 // This field holds the DIRT ID, ( usage  ) of the failed VDPA entry
#define NV_UCODE_FOOTNOTE_BCRT2X_VDPA_ENTRY_VERIFY_HASH_MISMATCH_VDPA_VERSION                               31:24 // This field holds the version of VDPA Entry Structure of the failed VDPA entry



#endif // UCODE_POSTCODES_H
