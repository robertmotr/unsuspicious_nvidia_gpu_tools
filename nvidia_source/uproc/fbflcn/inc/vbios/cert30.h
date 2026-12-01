#if !defined(__CERT30_H__INCLUDED_)
#define __CERT30_H__INCLUDED_

#if defined(NV_FALCON) || defined(GCC_FALCON)
#pragma pack(1)
#else
#pragma pack(push, 1)
#endif

#include "cert20.h"

/*-------------------------------------------------------*/
/*                                                       */
/* Certificate structures and defines                    */
/*                                                       */
/*-------------------------------------------------------*/

#define BCRT30_MAX_NAME_LENGTH              MAX_NAME_LENGTH              //   32
#define BCRT30_IMAGE_VERSION_STRING_LENGTH  IMAGE_VERSION_STRING_LENGTH  //   20

#define BCRT30_SHA256_SIZE             BCRT20_SHA256_SIZE                //   32
#define BCRT30_DMHASH_SIZE             BCRT20_DMHASH_SIZE                //   16
#define BCRT30_FNV128HASH_SIZE         BCRT20_FNV128HASH_SIZE            //   16
#define BCRT30_AES128_SIZE             BCRT20_AES128_SIZE                //   BCRT20_DMHASH_SIZE
#define BCRT30_AES256_SIZE             (BCRT30_AES128_SIZE * 2)
#define BCRT30_3AES128_SIG_SIZE        BCRT20_3AES128_SIG_SIZE           //   32
#define BCRT30_RSA_MODULUS             BCRT20_RSA_MODULUS                //   128
#define BCRT30_RSA1K_SIG_SIZE          BCRT20_RSA1K_SIG_SIZE             //   128
#define BCRT30_RSA2K_SIG_SIZE          BCRT20_RSA2K_SIG_SIZE             //   256
#define BCRT30_RSA3K_MODULUS           BCRT20_RSA3K_MODULUS              //   384
#define BCRT30_RSA3K_SIG_SIZE          BCRT20_RSA3K_SIG_SIZE             //   384
#define BCRT30_RSA3K_SIG_BITS_SIZE     BCRT20_RSA3K_SIG_BITS_SIZE        //   8 * BCRT20_RSA3K_SIG_SIZE
#define BCRT30_RSA4K_SIG_SIZE          BCRT20_RSA4K_SIG_SIZE             //   512
#define BCRT30_RSA4K_SIG_BITS_SIZE     BCRT20_RSA4K_SIG_BITS_SIZE        //   8 * BCRT20_RSA4K_SIG_SIZE
#define BCRT30_ECC256_SIG_SIZE         BCRT20_ECC256_SIG_SIZE            //   32
#define BCRT30_RSAPADDING_TYPE_PKCS1   BCRT20_RSAPADDING_TYPE_PKCS1      //    1
#define BCRT30_RSAPADDING_TYPE_PSS     BCRT20_RSAPADDING_TYPE_PSS        //    2

#define BCRT30_MAX_CERT_COUNT           MAX_CERT20_CERT_COUNT            //   5
#define BCRT30_MAX_SIG_COUNT            MAX_CERT20_SIG_COUNT             //   5

#define BCRT30_MAX_VDPA_COUNT           MAX_CERT20_VDPA_COUNT            //   1
#define BCRT30_MAX_FORMATTER_LENGTH     MAX_CERT20_FORMATTER_LENGTH      //   256
#define BCRT30_MAX_FORMATTER_DIGITS     MAX_CERT20_FORMATTER_DIGITS      //   8

#define BCRT30_MAX_EXT_IMAGE_INSTANCES  MAX_EXT_IMAGE_INSTANCES          //   2

#define BCRT30_RAW_ECID_SIZE            BCRT20_RAW_ECID_SIZE             //   16

#define NV_BCRT30_PCI_ROM_CODE_TYPE_X86    0x00
#define NV_BCRT30_PCI_ROM_CODE_TYPE_EFI    0x03
#define NV_BCRT30_PCI_ROM_CODE_TYPE_IFR    0x4E                          // note: IFR is not a PCI ROM,  but we need a value to differentiate IFR from PCI ROM X86 Code Type
#define NV_BCRT30_PCI_ROM_CODE_TYPE_EXT    0xE0
#define NV_BCRT30_PCI_ROM_CODE_TYPE_NBSI   0x70


/* Certificate main body  */

// typedef struct {
//    char pubKeyArray[BCRT20_RSA_MODULUS];
//    NvU32 Exponent;            /*  Store Key length, Algorithm Info and etc.   */
// } BCRT20RSA1KPUBKEY_S, *BCRT20RSA1KPUBKEY_SPTR;
#define  BCRT30RSA1KPUBKEY_S     BCRT20RSA1KPUBKEY_S
#define  BCRT30RSA1KPUBKEY_SPTR  BCRT20RSA1KPUBKEY_SPTR

// typedef struct {
//    char pubKeyArray[BCRT20_RSA3K_MODULUS];
//    NvU32 Exponent;            /*  Store Key length, Algorithm Info and etc.   */
// } BCRT20RSA3KPUBKEY_S, *BCRT20RSA3KPUBKEY_SPTR;

#define  BCRT30RSA3KPUBKEY_S     BCRT20RSA3KPUBKEY_S
#define  BCRT30RSA3KPUBKEY_SPTR  BCRT20RSA3KPUBKEY_SPTR

/* Defines for algoType field */
#define    NV_BCRT30_ALGOTYPE_HASHTYPE                   NV_BCRT20_ALGOTYPE_HASHTYPE                   //   7:0
#define    NV_BCRT30_ALGOTYPE_HASHTYPE_DMOVERAES128      NV_BCRT20_ALGOTYPE_HASHTYPE_DMOVERAES128      //     1
#define    NV_BCRT30_ALGOTYPE_HASHTYPE_SHA256            NV_BCRT20_ALGOTYPE_HASHTYPE_SHA256            //     2
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE                 NV_BCRT20_ALGOTYPE_CRYPTOTYPE                 //  15:8
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_RSA1024         NV_BCRT20_ALGOTYPE_CRYPTOTYPE_RSA1024         //     1
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_RSA3072         NV_BCRT20_ALGOTYPE_CRYPTOTYPE_RSA3072         //     2
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_ECDSA256        NV_BCRT20_ALGOTYPE_CRYPTOTYPE_ECDSA256        //     3
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_RSAPSS3072      4
#define    NV_BCRT30_ALGOTYPE_HASHTYPE_ALT               NV_BCRT20_ALGOTYPE_HASHTYPE_ALT               // 23:16
#define    NV_BCRT30_ALGOTYPE_HASHTYPE_ALT_DMOVERAES128  NV_BCRT20_ALGOTYPE_HASHTYPE_ALT_DMOVERAES128  //     1
#define    NV_BCRT30_ALGOTYPE_HASHTYPE_ALT_SHA256        NV_BCRT20_ALGOTYPE_HASHTYPE_ALT_SHA256        //     2
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_ALT             NV_BCRT20_ALGOTYPE_CRYPTOTYPE_ALT             // 31:24
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_ALT_AES128      NV_BCRT20_ALGOTYPE_CRYPTOTYPE_ALT_AES128      //     1
#define    NV_BCRT30_ALGOTYPE_CRYPTOTYPE_ALT_3AES128     NV_BCRT20_ALGOTYPE_CRYPTOTYPE_ALT_3AES128     //     2

/* Defines for flag field */                                                                           //
#define    NV_BCRT30_FLAG_EXTENSION_PRESENT              NV_BCRT20_FLAG_EXTENSION_PRESENT              //   0:0
#define    NV_BCRT30_FLAG_EXTENSION_PRESENT_NO           NV_BCRT20_FLAG_EXTENSION_PRESENT_NO           //     0
#define    NV_BCRT30_FLAG_EXTENSION_PRESENT_YES          NV_BCRT20_FLAG_EXTENSION_PRESENT_YES          //     1

#define    NV_BCRT30_FLAG_PUBKEY_PRESENT                 NV_BCRT20_FLAG_PUBKEY_PRESENT                 //   1:1
#define    NV_BCRT30_FLAG_PUBKEY_PRESENT_NO              NV_BCRT20_FLAG_PUBKEY_PRESENT_NO              //     0
#define    NV_BCRT30_FLAG_PUBKEY_PRESENT_YES             NV_BCRT20_FLAG_PUBKEY_PRESENT_YES             //     1

#define    NV_BCRT30_FLAG_PROD_ALTSIG_PRESENT            NV_BCRT20_FLAG_PROD_ALTSIG_PRESENT            //   2:2
#define    NV_BCRT30_FLAG_PROD_ALTSIG_PRESENT_NO         NV_BCRT20_FLAG_PROD_ALTSIG_PRESENT_NO         //     0
#define    NV_BCRT30_FLAG_PROD_ALTSIG_PRESENT_YES        NV_BCRT20_FLAG_PROD_ALTSIG_PRESENT_YES        //     1

#define    NV_BCRT30_FLAG_DEBUG_ALTSIG_PRESENT           NV_BCRT20_FLAG_DEBUG_ALTSIG_PRESENT           //   3:3
#define    NV_BCRT30_FLAG_DEBUG_ALTSIG_PRESENT_NO        NV_BCRT20_FLAG_DEBUG_ALTSIG_PRESENT_NO        //     0
#define    NV_BCRT30_FLAG_DEBUG_ALTSIG_PRESENT_YES       NV_BCRT20_FLAG_DEBUG_ALTSIG_PRESENT_YES       //     1


#define    NV_BCRT30_TYPE_CERT                           NV_BCRT20_TYPE_CERT                           //  23:0
#define    NV_BCRT30_TYPE_CERT_ROOT                      NV_BCRT20_TYPE_CERT_ROOT                      //     1
#define    NV_BCRT30_TYPE_CERT_MASTER                    NV_BCRT20_TYPE_CERT_MASTER                    //     2
#define    NV_BCRT30_TYPE_CERT_NVD                       NV_BCRT20_TYPE_CERT_NVD                       //     3
#define    NV_BCRT30_TYPE_CERT_AED                       NV_BCRT20_TYPE_CERT_AED                       //     4
#define    NV_BCRT30_TYPE_CERT_NVA                       NV_BCRT20_TYPE_CERT_NVA                       //     5
#define    NV_BCRT30_TYPE_CERT_PP                        NV_BCRT20_TYPE_CERT_PP                        //     6
#define    NV_BCRT30_TYPE_CERT_PD                        NV_BCRT20_TYPE_CERT_PD                        //     7
#define    NV_BCRT30_TYPE_CERT_XOC                       NV_BCRT20_TYPE_CERT_XOC                       //     8
#define    NV_BCRT30_TYPE_CERT_NVL                       NV_BCRT20_TYPE_CERT_NVL                       //     9
#define    NV_BCRT30_TYPE_CERT_BASELINE                  NV_BCRT20_TYPE_CERT_BASELINE                  //    10
#define    NV_BCRT30_TYPE_CERT_PSDL                      NV_BCRT20_TYPE_CERT_PSDL                      //    11
#define    NV_BCRT30_TYPE_CERT_HULK                      NV_BCRT20_TYPE_CERT_HULK                      //    12      // Type 12 is for Post Devinit Licenses
#define    NV_BCRT30_TYPE_CERT_NVF_ENG                   NV_BCRT20_TYPE_CERT_NVF_ENG                   //    13
#define    NV_BCRT30_TYPE_CERT_PARTNER_READ_ONLY         NV_BCRT20_TYPE_CERT_PARTNER_READ_ONLY         //    14
#define    NV_BCRT30_TYPE_CERT_HULK_PRE_DEVINIT          NV_BCRT20_TYPE_CERT_HULK_PRE_DEVINIT          //    15      // New HULK type for pre devinit licenses
#define    NV_BCRT30_TYPE_CERT_FEATURE_IST               16                                            // IST  Feature Certificate

#define    NV_BCRT30_TYPE_INSTANCE                       NV_BCRT20_TYPE_INSTANCE                       //  31:24    // Only used for KEY ID

#define    BCRT30_IS_FEATURE_CERT( x ) ( ( (x) == NV_BCRT30_TYPE_CERT_FEATURE_IST) )
#define    BCRT30_IS_VENDOR_CERT                         VENDOR_CERT_BOOL
#define    BCRT30_IS_MASTER_CERT                         MASTER_CERT_BOOL


// typedef struct {
//   NvU32           version;                         /* Version of Certificate structure  */
//   NvU32           size;                            /* Size of this struct               */
//   NvU32           serialNumber;                    /* serial Number of the Certificate  */
//   NvU32           sizeOfCertificate;               /* size of this certificate          */
//   NvU32           type;                            /* Certificate Type                  */
//   NvU32           algoType;                        /* Algorithm Type (DM Hash + RSA)    */
//   NvU32           flag;                            /* Flags for additional info         */
//   NvU32           issuerID;                        /* Issuer's ID                       */
//   NvU32           certOwnerID;                     /* Certificate owner's ID            */
//   //char            certOwnerName[MAX_NAME_LENGTH];  /* Certificate owner name string, null ended, Informational only should match with CertOwnerID */
//   NvU32           notBefore;                       /* Not valid before this time        */
//   NvU32           notAfter;                        /* Not Valid after this date         */
//   NvU8            pubKeyArray[BCRT20_RSA_MODULUS];
//   NvU32           Exponent;                                  /*  Store Key length, Algorithm Info and etc.   */
// //  BCRT20RSA1KPUBKEY  pubKeyRSA1K;                /* RSA 1024 Public Key               */
// } BCRT20CertMainRSA1024_S, *BCRT20CertMainRSA1024_SPTR;

#define    BCRT30CertMainRSA1024_S     BCRT20CertMainRSA1024_S
#define    BCRT30CertMainRSA1024_SPTR  BCRT20CertMainRSA1024_SPTR

// typedef struct {
//   NvU32           version;                         /* Version of Certificate structure  */
//   NvU32           size;                            /* Size of this struct               */
//   NvU32           serialNumber;                    /* serial Number of the Certificate  */
//   NvU32           sizeOfCertificate;               /* size of this certificate          */
//   NvU32           type;                            /* Certificate Type                  */
//   NvU32           algoType;                        /* Algorithm Type (DM Hash + RSA)    */
//   NvU32           flag;                            /* Flags for additional info         */
//   NvU32           issuerID;                        /* Issuer's ID                       */
//   NvU32           certOwnerID;                     /* Certificate owner's ID            */
//   //char            certOwnerName[MAX_NAME_LENGTH];  /* Certificate owner name string, null ended, Informational only should match with CertOwnerID */
//   NvU32           notBefore;                       /* Not valid before this time        */
//   NvU32           notAfter;                        /* Not Valid after this date         */
// } BCRT20CertMainNoPKCS_S, *BCRT20CertMainNoPKCS_SPTR;

#define    BCRT30CertMainNoPKCS_S       BCRT20CertMainNoPKCS_S
#define    BCRT30CertMainNoPKCS_SPTR    BCRT20CertMainNoPKCS_SPTR

/* Extension Linked list,  should locate right after BCRT20CertMain
 * Extersions are used  to define NTP Server, Security Level,  Debug Certificate Validity,
 * Vendor Privilege and other Nv Policy related information
*/

// typedef struct {
//     NvU32    version;            /*  arbitrary extension version */
//     NvU32    size;               /*  size of this structure  */
//     NvU32    entry_size;         /*  entry control header struct size */
//     NvU32    entryNum;           /*  number of extension entries */
// }BCRT20CertExtHeader_S, *BCRT20CertExtHeader_SPTR;

#define    BCRT30CertExtHeader_S     BCRT20CertExtHeader_S
#define    BCRT30CertExtHeader_SPTR  BCRT20CertExtHeader_SPTR

#define  NV_BCRT30_EXT_FLAG_FIRST_ENTRY                                 NV_BCRT20_EXT_FLAG_FIRST_ENTRY                         // 1
#define  NV_BCRT30_EXT_FLAG_LAST_ENTRY                                  NV_BCRT20_EXT_FLAG_LAST_ENTRY                          // 2

#define  NV_BCRT30_CERT_EXTENSION_TYPE_NTP                              NV_BCRT20_CERT_EXTENSION_TYPE_NTP                      // 1
#define  NV_BCRT30_CERT_EXTENSION_TYPE_BIOSMOD_SECURITY_LEVEL           NV_BCRT20_CERT_EXTENSION_TYPE_BIOSMOD_SECURITY_LEVEL   // 2
#define  NV_BCRT30_CERT_EXTENSION_TYPE_EXPIRATION_DAYS                  NV_BCRT20_CERT_EXTENSION_TYPE_EXPIRATION_DAYS          // 3
#define  NV_BCRT30_CERT_EXTENSION_TYPE_VENDOR_PRIVILEGE                 NV_BCRT20_CERT_EXTENSION_TYPE_VENDOR_PRIVILEGE         // 4
#define  NV_BCRT30_CERT_EXTENSION_TYPE_VENDOR_NAME_INFO                 NV_BCRT20_CERT_EXTENSION_TYPE_VENDOR_NAME_INFO         // 5
#define  NV_BCRT30_CERT_EXTENSION_TYPE_ECID_HASH                        NV_BCRT20_CERT_EXTENSION_TYPE_ECID_HASH                // 6
#define  NV_BCRT30_CERT_EXTENSION_TYPE_GPU_PERSONALITY                  NV_BCRT20_CERT_EXTENSION_TYPE_GPU_PERSONALITY          // 7      // UGPU
#define  NV_BCRT30_CERT_EXTENSION_TYPE_PSDL                             NV_BCRT20_CERT_EXTENSION_TYPE_PSDL                     // 8      // Private Security Debug License
#define  NV_BCRT30_CERT_EXTENSION_TYPE_RANDOM_NUMBER                    NV_BCRT20_CERT_EXTENSION_TYPE_RANDOM_NUMBER            // 9      // For AES signature
#define  NV_BCRT30_CERT_EXTENSION_TYPE_GPUID                            NV_BCRT20_CERT_EXTENSION_TYPE_GPUID                    //10      // GPUID
#define  NV_BCRT30_CERT_EXTENSION_TYPE_DEVID                            NV_BCRT20_CERT_EXTENSION_TYPE_DEVID                    //11      // DevID

// typedef struct {
//     NvU32    prev_cert_ext;      /*  offset of previous cert extension. 0 if first one  */
//     NvU32    next_cert_ext;      /*  offset of next cert extension   */
//     NvU32    ext_type;           /*  Cert Extension type, NTP Serve, Security Level and etc   */
//     NvU32    flag;               /*  Mark the beginning, end of the link list and etc. */
// }BCRT20CertExtEntry_S, *BCRT20CertExtEntry_SPTR;

#define BCRT30CertExtEntry_S     BCRT20CertExtEntry_S
#define BCRT30CertExtEntry_SPTR  BCRT20CertExtEntry_SPTR

// Type 3 is Debug Certificate EXPIRATION_DAYS
#define BCRT30_EXT_TYPE3_STRUCT_SIZE   CERT20_EXT_TYPE3_STRUCT_SIZE
// typedef struct {
//     NvU32  days;           /* EXPIRATION_DAYS  */
// }BCRT20CertExtType3_S, *BCRT20CertExtType3_SPTR;

#define BCRT30CertExtType3_S    BCRT20CertExtType3_S
#define BCRT30CertExtType3_SPTR BCRT20CertExtType3_SPTR

//  Type 4 is VENDOR_PRIVILEGE
#define BCRT30_EXT_TYPE4_STRUCT_SIZE  CERT20_EXT_TYPE4_STRUCT_SIZE
// typedef struct {
//     NvU32  vp;           /* Vendor privilege  */
// }BCRT20CertExtType4_S, *BCRT20CertExtType4_SPTR;

#define BCRT30CertExtType4_S    BCRT20CertExtType4_S
#define BCRT30CertExtType4_SPTR BCRT20CertExtType4_SPTR

// type 5, vendor name.

// Type 6 is for ECID.  it is a 32byte field
#define BCRT30_EXT_TYPE6_MAX_EXT_NUM               CERT20_EXT_TYPE6_MAX_EXT_NUM            //  125   // number of ECID could one Cert have
                                                                                           //
#define NV_BCRT30_EXT6_ECID_DESC_ALGO              NV_BCRT20_EXT6_ECID_DESC_ALGO           // 15:0
#define NV_BCRT30_EXT6_ECID_DESC_ALGO_SHA2         NV_BCRT20_EXT6_ECID_DESC_ALGO_SHA2      //    1   // ECID encoded by SHA2
#define NV_BCRT30_EXT6_ECID_DESC_ALGO_DMHASH       NV_BCRT20_EXT6_ECID_DESC_ALGO_DMHASH    //    2   // ECID encoded by dmhash(davies meyer hash)
#define NV_BCRT30_EXT6_ECID_DESC_ALGO_RAW          NV_BCRT20_EXT6_ECID_DESC_ALGO_RAW       //    3   // ECID raw data

#define BCRT30_EXT_TYPE6_STRUCT_SHA2_SIZE          CERT20_EXT_TYPE6_STRUCT_SHA2_SIZE       // 36
// typedef struct {
//     NvU32 ecid_desc;
//     char  ecid[32];   /* SHA2 hash of ECID */
// }BCRT20CertExtType6SHA2ECID_S, *BCRT20CertExtType6SHA2ECID_SPTR;
#define BCRT30CertExtType6SHA2ECID_S              BCRT20CertExtType6SHA2ECID_S
#define BCRT30CertExtType6SHA2ECID_SPTR           BCRT20CertExtType6SHA2ECID_SPTR

// typedef struct {
//     NvU32 ecid_desc;
//     char  ecid[16];   /* DM Hash of ECID */
// }BCRT20CertExtType6DMHashECID_S, *BCRT20CertExtType6DMHashECID_SPTR;
#define BCRT30CertExtType6DMHashECID_S    BCRT20CertExtType6DMHashECID_S
#define BCRT30CertExtType6DMHashECID_SPTR BCRT20CertExtType6DMHashECID_SPTR

// Type 7 is GPU Personality

#define BCRT30_EXT_TYPE7_MAX_EXT_NUM                        CERT20_EXT_TYPE7_MAX_EXT_NUM                 // 8

#define BCRT30_EXT_TYPE7_STRUCT_VER0_SIZE                   CERT20_EXT_TYPE7_STRUCT_VER0_SIZE            // 8

#define BCRT30_EXT_TYPE7_PERSONALITY_GeForce                CERT20_EXT_TYPE7_PERSONALITY_GeForce         // 1
#define BCRT30_EXT_TYPE7_PERSONALITY_Quadro                 CERT20_EXT_TYPE7_PERSONALITY_Quadro          // 2
#define BCRT30_EXT_TYPE7_PERSONALITY_Tesla                  CERT20_EXT_TYPE7_PERSONALITY_Tesla           // 3
#define BCRT30_EXT_TYPE7_PERSONALITY_HULK                   CERT20_EXT_TYPE7_PERSONALITY_HULK            // 4

#define NV_BCRT30_EXT7_PROC_FLAG_LOG_REGOVERRIDE            NV_CERT20_EXT7_PROC_FLAG_LOG_REGOVERRIDE         // 0:0
#define NV_BCRT30_EXT7_PROC_FLAG_LOG_REGOVERRIDE_YES        NV_CERT20_EXT7_PROC_FLAG_LOG_REGOVERRIDE_YES     //   1       // Record register overrode as a log. Replacing CERT20_EXT_TYPE7_PROC_FLAG_LOG_REGOVERRIDE
#define NV_BCRT30_EXT7_PROC_FLAG_LOG_REGOVERRIDE_NO         NV_CERT20_EXT7_PROC_FLAG_LOG_REGOVERRIDE_NO      //   0       // Record register overrode as a log. Replacing CERT20_EXT_TYPE7_PROC_FLAG_LOG_REGOVERRIDE
#define NV_BCRT30_EXT7_PROC_FLAG_BSI_REGOVERRIDE            NV_CERT20_EXT7_PROC_FLAG_BSI_REGOVERRIDE         // 1:1
#define NV_BCRT30_EXT7_PROC_FLAG_BSI_REGOVERRIDE_YES        NV_CERT20_EXT7_PROC_FLAG_BSI_REGOVERRIDE_YES     //   1       // Processing Register Overrides to BRSS struc in BSI memory. Replacing CERT20_EXT_TYPE7_PROC_FLAG_PROCESS_BSI_REGOVERRIDE
#define NV_BCRT30_EXT7_PROC_FLAG_BSI_REGOVERRIDE_NO         NV_CERT20_EXT7_PROC_FLAG_BSI_REGOVERRIDE_NO      //   0       // Processing Register Overrides to BRSS struc in BSI memory. Replacing CERT20_EXT_TYPE7_PROC_FLAG_PROCESS_BSI_REGOVERRIDE

#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_ECID            NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_ECID         // 2:2       //   Flag used to indicate status of ECID matching
#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_ECID_YES        NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_ECID_YES     //   1
#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_ECID_NO         NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_ECID_NO      //   0

#define NV_BCRT30_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT        NV_CERT20_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT     // 3:3       //   Flag used to indicate if ext6 for ECID exists
#define NV_BCRT30_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT_YES    NV_CERT20_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT_YES //   1
#define NV_BCRT30_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT_NO     NV_CERT20_EXT7_PROC_FLAG_ID_ECID_EXT_PRESENT_NO  //   0


#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_DEVID           NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_DEVID        // 4:4       //   Flag used to indicate status of DevID matching
#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_DEVID_YES       NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_DEVID_YES    //   1
#define NV_BCRT30_EXT7_PROC_FLAG_ID_MATCHED_DEVID_NO        NV_CERT20_EXT7_PROC_FLAG_ID_MATCHED_DEVID_NO     //   0

// typedef struct {
//     NvU8    major_personality; //  1 = GeForce, 2 = Quadro, 3 = Tesla.  2 bytes
//     NvU16   minor_personality;
//     NvU8    reserved;            //
//     NvU16   reg_override_num;    //  number of register overrides
//     NvU16   feat_table_version;  //  feature table data structure Version. 2 bytes
// }BCRT20CertExtType7_S, *BCRT20CertExtType7_SPTR;
#define BCRT30CertExtType7_S     BCRT20CertExtType7_S
#define BCRT30CertExtType7_SPTR  BCRT20CertExtType7_SPTR

#define NV_BCRT30_EXT_T7_QUADRO_VGPU_DEFAULT     EXT_T7_QUADRO_VGPU_DEFAULT     // 0    // feature kept as default
#define NV_BCRT30_EXT_T7_QUADRO_VGPU_ENABLE      EXT_T7_QUADRO_VGPU_ENABLE      // 1    // enalbe feature
#define NV_BCRT30_EXT_T7_QUADRO_VGPU_DISABLE     EXT_T7_QUADRO_VGPU_DISABLE     // 2    // disable feature
#define NV_BCRT30_EXT_T7_QUADRO_VGPU_MASK        EXT_T7_QUADRO_VGPU_MASK        // 3    //  mask

#define NV_BCRT30_EXT_TYPE7_QUADRO_STRUCTVER1_SIZE  CERT20_EXT_TYPE7_QUADRO_STRUCTVER1_SIZE   // 4
// typedef struct {
//     NvU32    features;           /* vgpu and etc.  */
// }BCRT20CertExtType7QuadroVer1_S, *BCRT20CertExtType7QuadroVer1_SPTR;
#define BCRT30CertExtType7QuadroVer1_S     BCRT20CertExtType7QuadroVer1_S
#define BCRT30CertExtType7QuadroVer1_SPTR  BCRT20CertExtType7QuadroVer1_SPTR

#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG                    NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG             // 0:0
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG_YES                NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG_YES         // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG_NO                 NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_VBIOS_SIG_NO          // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG                  NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG           // 1:1
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG_YES              NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG_YES       // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG_NO               NV_BCRT20_EXT7_FEAT1_HULK_NVF_SKIP_DEVINIT_SIG_NO        // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE                NV_BCRT20_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE         // 2:2
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE_YES            NV_BCRT20_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE_YES     // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE_NO             NV_BCRT20_EXT7_FEAT1_HULK_NVF_ALLOW_EEPROM_ERASE_NO      // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_STRICT_ID_MATCH                       NV_BCRT20_EXT7_FEAT1_HULK_STRICT_ID_MATCH                // 3:3
#define NV_BCRT30_EXT7_FEAT1_HULK_STRICT_ID_MATCH_YES                   NV_BCRT20_EXT7_FEAT1_HULK_STRICT_ID_MATCH_YES            // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_STRICT_ID_MATCH_NO                    NV_BCRT20_EXT7_FEAT1_HULK_STRICT_ID_MATCH_NO             // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0               NV_BCRT20_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0        // 4:4
#define NV_BCRT30_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0_YES           NV_BCRT20_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0_YES    // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0_NO            NV_BCRT20_EXT7_FEAT1_HULK_EXECUTE_AT_PRIV_LEVEL_0_NO     // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP                  NV_BCRT20_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP           // 5:5
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP_YES              NV_BCRT20_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP_YES       // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP_NO               NV_BCRT20_EXT7_FEAT1_HULK_NVF_BYPASS_SMBPBI_WP_NO        // 0

#define NV_BCRT30_EXT7_FEAT1_HULK_FEATURE_TYPE                          NV_BCRT20_EXT7_FEAT1_HULK_FEATURE_TYPE                   // 31:24
#define NV_BCRT30_EXT7_FEAT1_HULK_FEATURE_TYPE_INST_IN_SYS              NV_BCRT20_EXT7_FEAT1_HULK_FEATURE_TYPE_INST_IN_SYS       // 1
#define NV_BCRT30_EXT7_FEAT1_HULK_FEATURE_TYPE_I1500_DATA_UNLOCK        NV_BCRT20_EXT7_FEAT1_HULK_FEATURE_TYPE_I1500_DATA_UNLOCK // 2


#define NV_BCRT30_CERT_EXT_TYPE7_FEAT_STRUCTVER1_SIZE                   CERT20_EXT_TYPE7_FEAT_STRUCTVER1_SIZE                    // 4
// typedef struct {
//     NvU32    features;           /* hulk and etc.  */
// }BCRT20CertExtType7FeatVer1_S, *BCRT20CertExtType7FeatVer1_SPTR;
#define BCRT30CertExtType7FeatVer1_S    BCRT20CertExtType7FeatVer1_S
#define BCRT30CertExtType7FeatVer1_SPTR BCRT20CertExtType7FeatVer1_SPTR


#define NV_BCRT30_EXT_TYPE7_SW_FEATURE_SIZE          CERT20_EXT_TYPE7_SW_FEATURE_SIZE           // 12

#define NV_BCRT30_EXT_TYPE7_REGOVERRIDE_TYPE         CERT20_EXT_TYPE7_REGOVERRIDE_TYPE          // 31:28
#define NV_BCRT30_EXT_TYPE7_REGOVERRIDE_TYPE_BAR0    CERT20_EXT_TYPE7_REGOVERRIDE_TYPE_BAR0     // 0
#define NV_BCRT30_EXT_TYPE7_REGOVERRIDE_TYPE_BSI     CERT20_EXT_TYPE7_REGOVERRIDE_TYPE_BSI      // 0x8
#define NV_BCRT30_EXT_TYPE7_OPCODE                   CERT20_EXT_TYPE7_OPCODE                    // 27:24
#define NV_BCRT30_EXT_TYPE7_OPCODE_RMW               CERT20_EXT_TYPE7_OPCODE_RMW                // 0         // Read modify write
#define NV_BCRT30_EXT_TYPE7_OPCODE_RBV               CERT20_EXT_TYPE7_OPCODE_RBV                // 1         // Read back verify
#define NV_BCRT30_EXT_TYPE7_OPCODE_RMW_RBV           CERT20_EXT_TYPE7_OPCODE_RMW_RBV            // 2         // Read modify write with Read back verify
#define NV_BCRT30_EXT_TYPE7_OPCODE_DELAY             CERT20_EXT_TYPE7_OPCODE_DELAY              // 3         // Delay in ns

//  note:  if CERT20_EXT_TYPE7_REGOVERRIDE_TYPE field is set with _BSI,  _REGOVERRIDE_ADDR field is a don't care
#define NV_BCRT30_EXT_TYPE7_REGOVERRIDE_ADDR         CERT20_EXT_TYPE7_REGOVERRIDE_ADDR          // 23:0

// typedef struct {
//     NvU32    addr;               /* Level 3 register address  */
//     NvU32    mask;               /* register mask  */
//     NvU32    data;               /* register data  */
// }BCRT20CertExtType7RegOverride_S, *BCRT20CertExtType7RegOverride_SPTR;
#define BCRT30CertExtType7RegOverride_S     BCRT20CertExtType7RegOverride_S
#define BCRT30CertExtType7RegOverride_SPTR  BCRT20CertExtType7RegOverride_SPTR

// Personality Request. Note: Not part of Certificate, used in UGPU
// typedef struct {
//     NvU8    major_personality; //  1 = GeForce, 2 = Quadro, 3 = Tesla.  2 bytes
//     NvU16   minor_personality;
//     NvU8    reserved;            //
// }  BCRT20GPUPersReq_S, * BCRT20GPUPersReq_SPTR;
#define BCRT30GPUPersReq_S     BCRT20GPUPersReq_S
#define BCRT30GPUPersReq_SPTR  BCRT20GPUPersReq_SPTR

// typedef struct {
//         /*  Certificate Private Key Signature,  should located at right after all the extention. */
//         char sig[BCRT20_RSA1K_SIG_SIZE];
// } BCRT20RSA1KSIG_S, *BCRT20RSA1KSIG_SPTR;
#define BCRT30RSA1KSIG_S     BCRT20RSA1KSIG_S
#define BCRT30RSA1KSIG_SPTR  BCRT20RSA1KSIG_SPTR

// typedef struct {
//     /*  Certificate AES HW Key Signature,  should located at right after PKC sig. */
//     char sig[BCRT30_SHA256_SIZE];
// } BCRT20AESSIG_S, *BCRT20AESSIG_SPTR;
#define BCRT30AESSIG_S    BCRT20AESSIG_S
#define BCRT30AESSIG_SPTR BCRT20AESSIG_SPTR

// Type 10 GPU IDs
#define NV_BCRT30_EXT_TYPE10_GPUID_NO_GPUID                  CERT20_EXT_TYPE10_GPUID_NO_GPUID              // 0
#define NV_BCRT30_EXT_TYPE10_GPUID_GM20X                     CERT20_EXT_TYPE10_GPUID_GM20X                 // 1
#define NV_BCRT30_EXT_TYPE10_GPUID_GM206                     CERT20_EXT_TYPE10_GPUID_GM206                 // 2
#define NV_BCRT30_EXT_TYPE10_GPUID_GP100                     CERT20_EXT_TYPE10_GPUID_GP100                 // 3
#define NV_BCRT30_EXT_TYPE10_GPUID_GP104                     CERT20_EXT_TYPE10_GPUID_GP104                 // 4
#define NV_BCRT30_EXT_TYPE10_GPUID_TU10X                     CERT20_EXT_TYPE10_GPUID_TU10X                 // 7
#define NV_BCRT30_EXT_TYPE10_GPUID_TU10X_RSA3K               CERT20_EXT_TYPE10_GPUID_TU10X_RSA3K           // 8
#define NV_BCRT30_EXT_TYPE10_GPUID_TU11X                     CERT20_EXT_TYPE10_GPUID_TU11X                 // 9
#define NV_BCRT30_EXT_TYPE10_GPUID_GENERAL_RSAPSS_3K         CERT20_EXT_TYPE10_GPUID_GENERAL_RSAPSS_3K     //10

#define NV_BCRT30_EXT_TYPE10_STRUCT_SIZE                     CERT20_EXT_TYPE10_STRUCT_SIZE                 // 4
// typedef struct {
//     NvU32   gpuid;
// }  BCRT20CertExtType10_S, * BCRT20CertExtType10_SPTR;
#define BCRT20CertExtType10_S      BCRT20CertExtType10_S
#define BCRT20CertExtType10_SPTR   BCRT20CertExtType10_SPTR

// Type 11 Dev IDs
#define NV_BCRT30_EXT_TYPE11_MAX_EXT_NUM        CERT20_EXT_TYPE11_MAX_EXT_NUM   //  16   // number of DevID could one Cert have
#define NV_BCRT30_EXT11_DEVID                   NV_BCRT20_EXT11_DEVID           // 15:0

#define NV_BCRT30_EXT_TYPE11_STRUCT_SIZE        CERT20_EXT_TYPE11_STRUCT_SIZE   // 4
// typedef struct {
//     NvU32   devid;
// }  BCRT20CertExtType11_S, * BCRT20CertExtType11_SPTR;
#define BCRT30CertExtType11_S     BCRT20CertExtType11_S
#define BCRT30CertExtType11_SPTR  BCRT20CertExtType11_SPTR

/*---------------------------------------------------------------------

    VDPA Table structures
----------------------------------------------------------------------*/

#define NV_BCRT30_FMT_CHAR        CERT20_FMT_CHAR          // 'b'
#define NV_BCRT30_FMT_REPEAT      CERT20_FMT_REPEAT        // 'r'
#define NV_BCRT30_FMT_REPEAT_END  CERT20_FMT_REPEAT_END    // 'R'
#define NV_BCRT30_FMT_SKIP        CERT20_FMT_SKIP          // 'i'


/* VDPA table header structures */
#define NV_BCRT30_VDPA_HEADER_IMG_ID_VER_SIZE_VERSION     NV_BCRT20_VDPA_HEADER_IMG_ID_VER_SIZE_VERSION    // 15:0
#define NV_BCRT30_VDPA_HEADER_IMG_ID_VER_SIZE_VERSION_1   NV_BCRT20_VDPA_HEADER_IMG_ID_VER_SIZE_VERSION_1  //   1

#define NV_BCRT30_VDPA_HEADER_IMG_ID_VER_SIZE_SIZE        NV_BCRT20_VDPA_HEADER_IMG_ID_VER_SIZE_SIZE       // 31:16

#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IMGDEVID_DEVID     NV_BCRT20_VDPA_HEADER_IMG_ID_IMGDEVID_DEVID      // 15:0

#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_GUID                0:0
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_GUID_NO             0         // hash not cover GUID
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_GUID_YES            1         // hash covers GUID
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_BOARDID             1:1
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_BOARDID_NO          0         // hash not cover Board ID
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_BOARDID_YES         1         // hash covers Board ID
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_MAGIC_NUM           2:2
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_MAGIC_NUM_NO        0         // hash not cover magic number
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_MAGIC_NUM_YES       1         // hash covers  magic number
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_VBIOS_VERSION       3:3
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_VBIOS_VERSION_NO    0         // hash not cover magic number
#define NV_BCRT30_VDPA_HEADER_IMG_ID_1_IDSELECT_VBIOS_VERSION_YES   1         // hash covers  magic number

// ID struct variant 1,  with selectable ID coverage by hash
typedef struct {
     NvU32      ver_size;                                              /* Version and Size field */
     NvU32      imgDevID;                                              /* DevID in VBIOS image.  Only lower 16bit used now.  */
     NvU32      idSelect;                                              /* Select ID covered by SHA256 hash in hash  */
     NvU8       hash[BCRT30_SHA256_SIZE];                              /* SHA256 HASH of build version and magic number.  */
}BCRT30_VDPA_IMG_ID_1_S, *BCRT30_VDPA_IMG_ID_1_SPTR;

#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_SIZE           NV_BCRT20_VDPA_HEADER_LOC_CTRL_SIZE_SIZE             // 19:0
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_INSTANCE       NV_BCRT20_VDPA_HEADER_LOC_CTRL_SIZE_INSTANCE         // 23:20
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE      NV_BCRT20_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE        // 31:24
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE_X86  NV_BCRT30_PCI_ROM_CODE_TYPE_X86        // 0x00
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE_EFI  NV_BCRT30_PCI_ROM_CODE_TYPE_EFI        // 0x03
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE_IFR  NV_BCRT30_PCI_ROM_CODE_TYPE_IFR        // 0x4E
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE_EXT  NV_BCRT30_PCI_ROM_CODE_TYPE_EXT        // 0xE0
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_SIZE_CODE_TYPE_NBSI NV_BCRT30_PCI_ROM_CODE_TYPE_NBSI       // 0x70

#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_TOTAL       VDPA_HEADER_LOC_CTRL_TOTAL                     //  5    // Total structure array count. Currently 5
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_IFR_IDX     VDPA_HEADER_LOC_CTRL_IFR_IDX                   //  0    // array index for IFR section location information
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_X86_IDX     VDPA_HEADER_LOC_CTRL_X86_IDX                   //  1    // array index for X86 PCI ROM location information
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_EXT_IDX     VDPA_HEADER_LOC_CTRL_EXT_IDX                   //  2    // array index for extended PCI ROM location information (used for all instances assumed to be contiguous)
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_UEFI        3                                              // array index for UEFI PCI ROM location information
#define  NV_BCRT30_VDPA_HEADER_LOC_CTRL_INFOROM     4                                              // array index for Inforom PCI ROM location information

//typedef struct {
//    NvU32      offset;												 /* offset into image.  Note,  IFR area is not counted for PCI ROM offset */
//    NvU32      size;                                                 /* size of the IFR or PCI ROM image.  Code type is at upper 8bits */
//}BCRT20_VDPA_LOC_CTRL_S, *BCRT20_VDPA_LOC_CTRL_SPTR;
#define  BCRT30_VDPA_LOC_CTRL_S     BCRT20_VDPA_LOC_CTRL_S
#define  BCRT30_VDPA_LOC_CTRL_SPTR  BCRT20_VDPA_LOC_CTRL_SPTR


// Defines for VDPA table header:

#define NV_BCRT30_VDPA_HEADER_MAX_SIZE                        NV_CRT20_VDPA_HEADER_MAX_SIZE                        //   128

#define NV_BCRT30_VDPA_HEADER_VERSION                         NV_CRT20_VDPA_HEADER_VERSION                         //   7:0      // Header struct version
#define NV_BCRT30_VDPA_HEADER_VERSION_V1                      NV_CRT20_VDPA_HEADER_VERSION_V1                      //   1
#define NV_BCRT30_VDPA_HEADER_VERSION_V2                      NV_CRT20_VDPA_HEADER_VERSION_V2                      //   2
#define NV_BCRT30_VDPA_HEADER_VERSION_LOC_VERSION             NV_CRT20_VDPA_HEADER_VERSION_LOC_VERSION             //   15:8     // LOC struct version
#define NV_BCRT30_VDPA_HEADER_VERSION_LOC_VERSION_V1          NV_CRT20_VDPA_HEADER_VERSION_LOC_VERSION_V1          //   1
#define NV_BCRT30_VDPA_HEADER_VERSION_LOC_ARRAY_SIZE          NV_CRT20_VDPA_HEADER_VERSION_LOC_ARRAY_SIZE          //   23:16     // LOC struct array size
#define NV_BCRT30_VDPA_HEADER_VERSION_LOC_ARRAY_SIZE_CURRENT  NV_CRT20_VDPA_HEADER_VERSION_LOC_ARRAY_SIZE_CURRENT  //   VDPA_HEADER_LOC_CTRL_TOTAL     // LOC struct array size

#define NV_BCRT30_VDPA_HEADER_ALGO_HASH                       NV_CRT20_VDPA_HEADER_ALGO_HASH                       //   7:0
#define NV_BCRT30_VDPA_HEADER_ALGO_HASH_DMHASH                NV_CRT20_VDPA_HEADER_ALGO_HASH_DMHASH                //   1        // deprecated
#define NV_BCRT30_VDPA_HEADER_ALGO_HASH_SHA256                NV_CRT20_VDPA_HEADER_ALGO_HASH_SHA256                //   2
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO                     NV_CRT20_VDPA_HEADER_ALGO_CRYPTO                     //  15:8      // for header signature, usage flash security
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_NONE                0                                                    //   No VDPA table signature required
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_AES128              NV_CRT20_VDPA_HEADER_ALGO_CRYPTO_AES128              //   1
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSA1024             NV_CRT20_VDPA_HEADER_ALGO_CRYPTO_RSA1024             //   2
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSA2048             3
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSA3072             4
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_ECDSA256            5
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSAPSS2048          6
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSAPSS3072          7
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_RSAPSS4096          8
#define NV_BCRT30_VDPA_HEADER_ALGO_CRYPTO_AES256              9

#define NV_BCRT30_VDPA_HEADER_ENTRYNUM1_NORMAL                NV_CRT20_VDPA_HEADER_ENTRY_NORMAL                    //   7:0     // Number of _MAJOR_NORMAL Type of VDPA entries in VDPA table
#define NV_BCRT30_VDPA_HEADER_ENTRYNUM1_INTBLK                NV_CRT20_VDPA_HEADER_ENTRY_INTBLK                    //  15:8     // Number of _MAJOR_INT_BLK Type of VDPA entries in VDPA table
#define NV_BCRT30_VDPA_HEADER_ENTRYNUM1_INTFMT                NV_CRT20_VDPA_HEADER_ENTRY_INTFMT                    //  23:16    // Number of _MAJOR_INT_FMT Type of VDPA entries in VDPA table

#define NV_BCRT30_VDPA_HEADER_SECZONE_INFO_SECZONE_NUM        NV_CRT20_VDPA_HEADER_SECZONE_INFO_SECZONE_NUM        //  7:0     // Total Security Zones supported.
#define NV_BCRT30_VDPA_HEADER_SECZONE_INFO_KEYSET_INDEX       NV_CRT20_VDPA_HEADER_SECZONE_INFO_KEYSET_INDEX       // 15:8     // Security zone key index. Not used in cert30.
#define NV_BCRT30_VDPA_HEADER_SECZONE_INFO_SIG_SIZE           NV_CRT20_VDPA_HEADER_SECZONE_INFO_SIG_SIZE           // 31:16    // one signature size for a security zone.  It includes signature header struct and signature

#define NV_BCRT30_VDPA_HEADER_FLAG_VDPA_SIGNED                NV_CRT20_VDPA_HEADER_FLAG_VDPA_SIGNED                //  0:0      // Flag to indicate VDPA table has been finalized by Nvflash
#define NV_BCRT30_VDPA_HEADER_FLAG_VDPA_SIGNED_NO             NV_CRT20_VDPA_HEADER_FLAG_VDPA_SIGNED_NO             //   0
#define NV_BCRT30_VDPA_HEADER_FLAG_VDPA_SIGNED_YES            NV_CRT20_VDPA_HEADER_FLAG_VDPA_SIGNED_YES            //   1
#define NV_BCRT30_VDPA_HEADER_FLAG_REBRAND_ENABLED            NV_CRT20_VDPA_HEADER_FLAG_REBRAND_ENABLED            //  1:1      // Flag to indicate rebrand enabled
#define NV_BCRT30_VDPA_HEADER_FLAG_REBRAND_ENABLED_NO         NV_CRT20_VDPA_HEADER_FLAG_REBRAND_ENABLED_NO         //   0
#define NV_BCRT30_VDPA_HEADER_FLAG_REBRAND_ENABLED_YES        NV_CRT20_VDPA_HEADER_FLAG_REBRAND_ENABLED_YES        //   1
#define NV_BCRT30_VDPA_HEADER_FLAG_PROJ_ID_PRESENT            NV_CRT20_VDPA_HEADER_FLAG_PROJ_ID_PRESENT            //  2:2      // Flag to indicate proj_id is present
#define NV_BCRT30_VDPA_HEADER_FLAG_PROJ_ID_PRESENT_NO         NV_CRT20_VDPA_HEADER_FLAG_PROJ_ID_PRESENT_NO         //   0
#define NV_BCRT30_VDPA_HEADER_FLAG_PROJ_ID_PRESENT_YES        NV_CRT20_VDPA_HEADER_FLAG_PROJ_ID_PRESENT_YES        //   1

#define  NV_BCRT30_MAX_PROJECTID_LENGTH   NV_BCRT2X_MAX_PROJECTID_LENGTH         //    6
#define  NV_BCRT30_MAX_PARTNER_LENGTH     NV_BCRT2X_MAX_PARTNER_LENGTH           //   20
#define  NV_BCRT30_MAX_SESSIONID_LENGTH   NV_BCRT2X_MAX_SESSIONID_LENGTH         //   20

// typedef  struct {
//          NvU8     projectId[NV_BCRT2X_MAX_PROJECTID_LENGTH];
//          NvU8     partner[NV_BCRT2X_MAX_PARTNER_LENGTH];
//          NvU8     sessionid[NV_BCRT2X_MAX_SESSIONID_LENGTH];
// } BCRT2X_PROJ_ID_S, *BCRT2X_PROJ_ID_SPTR;
#define BCRT30_PROJ_ID_S    BCRT2X_PROJ_ID_S
#define BCRT30_PROJ_ID_SPTR BCRT2X_PROJ_ID_SPTR

//VDPA header version 2, with BCRT30_VDPA_IMG_ID_1_S, for Cert Block Version 30
//Note:  proj_id moved out of VDPA header for Cert2.2
typedef struct {
    NvU32                   version;            /*  VDPA header version, location struct version, location array number */
    NvU32                   size;               /*  size of this structure                */
    NvU32                   algo;               /*  Algorithm control                     */
    NvU32                   entryNum1;          /*  entry numbers for different type of VDPA table  */
    NvU32                   entryNum2;          /*  entry numbers for different type of VDPA table - reserved for future use */
    NvU32                   blocksize;          /*  VDPA block size, include this header,  all VDPA entries and runtime signature of VDPA table */
    NvU32                   total_blocksize;    /*  total Internal blocksize, = blocksize + all Security zone signatures */
    NvU32                   seczone_info;       /*  information related to security zone, Including key set index, single key structure size, total security zones.  */
    NvU32                   seczone_info1;      /*  Additional information related to security zone. currently not used  */
    BCRT30_VDPA_IMG_ID_1_S  id;                 /*  IDs to match the underlying VBIOS image*/
    BCRT30_VDPA_LOC_CTRL_S  loc[NV_BCRT30_VDPA_HEADER_LOC_CTRL_TOTAL];  /*  Has offset and size information for each IFR or ROM location, it is used to help uCode get around VBIOS image file */
    NvU32                   flag;               /*  With VDPA table signed, GPU rebrand enabled and etc.   */
    NvU32                   rsvd;               /*  Reserved field                           */
} BCRT30_VDPA_HEADER_V2_S, *BCRT30_VDPA_HEADER_V2_SPTR;
// BCRT20_VDPA_HEADER_S, *BCRT20_VDPA_HEADER_SPTR;

/* VDPA table entries.  */
//  Note: VDPA table entries should located right after VDPA header.
//        VDPA entry data structure define is decided by these two fields: _TYPE_MAJOR  and _TYPE_VERSION
#define NV_BCRT30_VDPA_ENTRY_TYPE_MAJOR                  NV_BCRT20_VDPA_ENTRY_TYPE_MAJOR                 //   7:0       // VDPA type major
#define NV_BCRT30_VDPA_ENTRY_TYPE_MAJOR_NORMAL           NV_BCRT20_VDPA_ENTRY_TYPE_MAJOR_NORMAL          //    1        // Normal Type.  Indicate entry struct format is BCRT20_VDPA_ENTRY_NORMAL_S
#define NV_BCRT30_VDPA_ENTRY_TYPE_MAJOR_INT_BLK          NV_BCRT20_VDPA_ENTRY_TYPE_MAJOR_INT_BLK         //    2        // Internal Block. Indicate entry struct format is BCRT20_VDPA_ENTRY_INT_BLK_S
#define NV_BCRT30_VDPA_ENTRY_TYPE_MAJOR_NORMAL_FMT       NV_BCRT20_VDPA_ENTRY_TYPE_MAJOR_NORMAL_FMT      //    5        // Normal Type.  Indicate entry struct format is BCRT20_VDPA_ENTRY_NORMAL_FMT_S
#define NV_BCRT30_VDPA_ENTRY_TYPE_MAJOR_INT_FMT          NV_BCRT20_VDPA_ENTRY_TYPE_MAJOR_INT_FMT         //    6        // Internal with formatter. Indicate entry struct format is BCRT20_VDPA_ENTRY_INT_FMT_S
#define NV_BCRT30_VDPA_ENTRY_TYPE_MINOR                  NV_BCRT20_VDPA_ENTRY_TYPE_MINOR                 //  15:8       // VDPA type MINOR
#define NV_BCRT30_VDPA_ENTRY_TYPE_MINOR_IFR              NV_BCRT20_VDPA_ENTRY_TYPE_MINOR_IFR             //    1        // Indicates an entry for data in IFR
#define NV_BCRT30_VDPA_ENTRY_TYPE_MINOR_NORMAL           NV_BCRT20_VDPA_ENTRY_TYPE_MINOR_NORMAL          //    2        // Indicates an entry for data in Normal VBIOS image.
#define NV_BCRT30_VDPA_ENTRY_TYPE_MINOR_CERT_BLK         NV_BCRT20_VDPA_ENTRY_TYPE_MINOR_CERT_BLK        //    3        // Indicates an entry for data in Cert Block.

#define NV_BCRT30_VDPA_ENTRY_TYPE_DIRT_ID                27:16                                           //  DIRT ID,  used to be NV_BCRT20_VDPA_ENTRY_TYPE_USAGE

#define NV_BCRT30_VDPA_ENTRY_TYPE_VERSION                31:28                                           //  Version of this struct.   Used to be NV_BCRT20_VDPA_ENTRY_TYPE_VERSION
#define NV_BCRT30_VDPA_ENTRY_TYPE_VERSION_VER_0          0                                               //    0        // Version 0   Used to be NV_BCRT20_VDPA_ENTRY_TYPE_VERSION_VER_0
#define NV_BCRT30_VDPA_ENTRY_TYPE_VERSION_VER_1          1                                               //    1        // Version 1   Used to be NV_BCRT20_VDPA_ENTRY_TYPE_VERSION_VER_1

//  VDPA IntBlk entry defines
#define NV_BCRT30_VDPA_INTBLK_ENTRIES_MAX_NUMBER           NV_BCRT20_VDPA_INTBLK_ENTRIES_MAX_NUMBER             // 96
#define NV_BCRT30_VDPA_INTBLK_ENTRIES_MAX_SIZE             (NV_BCRT30_VDPA_INTBLK_ENTRIES_MAX_NUMBER * sizeof(BCRT30_VDPA_ENTRY_INT_BLK_BASE_S))

#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_SIZE             NV_BCRT20_VDPA_ENTRY_INT_BLK_SIZE_SIZE               // 19:0
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_INSTANCE         NV_BCRT20_VDPA_ENTRY_INT_BLK_SIZE_INSTANCE           // 23:20
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE        NV_BCRT20_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE          // 31:24
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE_X86    NV_BCRT30_PCI_ROM_CODE_TYPE_X86                      // 0x00
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE_EFI    NV_BCRT30_PCI_ROM_CODE_TYPE_EFI                      // 0x03
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE_EXT    NV_BCRT30_PCI_ROM_CODE_TYPE_EXT                      // 0xE0
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE_NBSI   NV_BCRT30_PCI_ROM_CODE_TYPE_NBSI                     // 0x70
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_SIZE_CODE_TYPE_IFR    NV_BCRT30_PCI_ROM_CODE_TYPE_IFR                      // 0x4E

#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_ALGO            NV_BCRT20_VDPA_ENTRY_INT_BLK_FLAG_ALGO                // 7:0     // Crypto Algo Control
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_ALGO_SHA256     1

#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE        31:8 // security zone bitmap for this entry
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_0      NV_BCRT30_VDPA_SEC_ZONE_0      //     0
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_1      NV_BCRT30_VDPA_SEC_ZONE_1      // BIT(0)  dedicated to ID matching, MetaData and VBIOS/VDPA integrality
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_2      NV_BCRT30_VDPA_SEC_ZONE_2      // BIT(1)  dedicated to VBIOS data
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_3      NV_BCRT30_VDPA_SEC_ZONE_3      // BIT(2)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_4      NV_BCRT30_VDPA_SEC_ZONE_4      // BIT(3)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_5      NV_BCRT30_VDPA_SEC_ZONE_5      // BIT(4)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_6      NV_BCRT30_VDPA_SEC_ZONE_6      // BIT(5)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_7      NV_BCRT30_VDPA_SEC_ZONE_7      // BIT(6)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_8      NV_BCRT30_VDPA_SEC_ZONE_8      // BIT(7)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_9      NV_BCRT30_VDPA_SEC_ZONE_9      // BIT(8)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_10     NV_BCRT30_VDPA_SEC_ZONE_10     // BIT(9)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_11     NV_BCRT30_VDPA_SEC_ZONE_11     // BIT(10)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_12     NV_BCRT30_VDPA_SEC_ZONE_12     // BIT(11)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_13     NV_BCRT30_VDPA_SEC_ZONE_13     // BIT(12)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_14     NV_BCRT30_VDPA_SEC_ZONE_14     // BIT(13)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_15     NV_BCRT30_VDPA_SEC_ZONE_15     // BIT(14)
#define NV_BCRT30_VDPA_ENTRY_INT_BLK_FLAG_SEC_ZONE_16     NV_BCRT30_VDPA_SEC_ZONE_16     // BIT(15)

typedef struct {
    NvU32 type;                        /* VBIOS Image type of this entry. */
    NvU32 offset_start;                /* VBIOS image staring offset for this entry */
    NvU32 size;                        /* data block size, PCI ROM code type and instance data */
    NvU32 flag;                        /* with algo type, security zone */
    NvU32 flag1;                       /* general purpose flags */
    char sig_hash[BCRT30_SHA256_SIZE]; /* Image Hash data from offset_start to offset_start + size */
}BCRT30_VDPA_ENTRY_INT_BLK_BASE_S, *BCRT30_VDPA_ENTRY_INT_BLK_BASE_SPTR;



#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_SIZE            NV_BCRT20_VDPA_ENTRY_NORMAL_SIZE_SIZE           //  19:0
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_INSTANCE        NV_BCRT20_VDPA_ENTRY_NORMAL_SIZE_INSTANCE       //  23:20
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE       NV_BCRT20_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE      //  31:24
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE_X86   NV_BCRT30_PCI_ROM_CODE_TYPE_X86  //  0x00
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE_EFI   NV_BCRT30_PCI_ROM_CODE_TYPE_EFI  //  0x03
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE_EXT   NV_BCRT30_PCI_ROM_CODE_TYPE_EXT  //  0xE0
#define NV_BCRT30_VDPA_ENTRY_NORMAL_SIZE_CODE_TYPE_NBSI  NV_BCRT30_PCI_ROM_CODE_TYPE_NBSI //  0x70

#define NV_BCRT30_VDPA_NORMAL_ENTRIES_MAX_NUMBER         NV_BCRT20_VDPA_NORMAL_ENTRIES_MAX_NUMBER        //  96
#define NV_BCRT30_VDPA_NORMAL_ENTRIES_MAX_SIZE           NV_BCRT20_VDPA_NORMAL_ENTRIES_MAX_SIZE          //  NV_BCRT20_VDPA_NORMAL_ENTRIES_MAX_NUMBER * sizeof(BCRT20_VDPA_ENTRY_NORMAL_BASE_S)

// Note: used for flash security
typedef struct {
    NvU32      type;             /*  VBIOS Image type of this entry.  */
    NvU32      offset_start;     /* VBIOS image staring offset for this entry */
    NvU32      size;             /* data block size,  PCI ROM code type and instance data */
    char       sig_hash[BCRT30_SHA256_SIZE];   /* Image Hash data from offset_start to offset_start + size  */
}BCRT30_VDPA_ENTRY_NORMAL_BASE_S, *BCRT30_VDPA_ENTRY_NORMAL_BASE_SPTR;

// security zone defines
#define NV_BCRT30_VDPA_SEC_ZONE_0        0         // 0 for non-secure not secured by any signature
#define NV_BCRT30_VDPA_SEC_ZONE_1        BIT(0)    // security zone 1,  secured by Signature root to BIOS Cert Root of Trust, dedicated to VBIOS image integrality and identity. It should cover Cert Block, including MetaData, Certs, IDs and structures of VDPA Entry
#define NV_BCRT30_VDPA_SEC_ZONE_2        BIT(1)    // security zone 2,  secured by Signature root to BIOS Cert Root of Trust, most of VBIOS tables assigned to this zone by default during its VDPA generation process
#define NV_BCRT30_VDPA_SEC_ZONE_3        BIT(2)    // security zone 3,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_4        BIT(3)    // security zone 4,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_5        BIT(4)    // security zone 5,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_6        BIT(5)    // security zone 6,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_7        BIT(6)    // security zone 7,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_8        BIT(7)    // security zone 8,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_9        BIT(8)    // security zone 9,  secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_10       BIT(9)    // security zone 10, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_11       BIT(10)   // security zone 11, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_12       BIT(11)   // security zone 12, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_13       BIT(12)   // security zone 13, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_14       BIT(13)   // security zone 14, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_15       BIT(14)   // security zone 15, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_16       BIT(15)   // security zone 16, secured by Signature root to BIOS Cert Root of Trust
#define NV_BCRT30_VDPA_SEC_ZONE_TOTAL    17     // total supported security zone

#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NONE    0  // No Key Needed.  security zone not signed
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD     1  // NVD  Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA     2  // NVA  Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP      3  // PP   Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD      4  // PD   Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC     5  // XOC  Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_UEFI    6  // UEFI Key signed security zone signature
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_IST     7  // IST  Key signed security zone signature

#define NV_BCRT30_VDPA_SEC_ZONE_KEY_TYPE_VBIOS_VENDOR_KEY ( BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD ) | \
                                                            BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA ) | \
                                                            BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP  ) | \
                                                            BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD  ) | \
                                                            BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC )   \
                                                          )
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_TYPE_UEFI_KEY         BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_UEFI )
#define NV_BCRT30_VDPA_SEC_ZONE_KEY_TYPE_IST_KEY          BIT( NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_IST )


// working structure used to control the matching between security zone and its key
typedef  struct
{
    NvU32  secZoneId;
    NvU32  keySelect;
}NV_BCRT30_SEC_ZONE_ID_KEY_PAIR_S, *NV_BCRT30_SEC_ZONE_ID_KEY_PAIR_SPTR;

// Note: VDPA Internal structure with formatter.  Used to describe data need to be secure are not contiguous.
//       Moved functionality from BCRT_FMT_HAT_ENTRY to this structure

#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_SIZE                       19:0
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_INSTANCE                   23:20
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_CODE_TYPE                  31:24
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_CODE_TYPE_X86              NV_BCRT30_PCI_ROM_CODE_TYPE_X86    // 0x00
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_CODE_TYPE_EFI              NV_BCRT30_PCI_ROM_CODE_TYPE_EFI    // 0x03
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_CODE_TYPE_EXT              NV_BCRT30_PCI_ROM_CODE_TYPE_EXT    // 0xE0
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_SIZE_CODE_TYPE_NBSI             NV_BCRT30_PCI_ROM_CODE_TYPE_NBSI   // 0x70

#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_ALGO                       7:0   // Crypto Algo Control
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_ALGO_DMHASH128             0
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_ALGO_SHA256                1

#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE                  31:8 // security zone bitmap for this entry
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_0                NV_BCRT30_VDPA_SEC_ZONE_0      //     0
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_1                NV_BCRT30_VDPA_SEC_ZONE_1      // BIT(0)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_2                NV_BCRT30_VDPA_SEC_ZONE_2      // BIT(1)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_3                NV_BCRT30_VDPA_SEC_ZONE_3      // BIT(2)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_4                NV_BCRT30_VDPA_SEC_ZONE_4      // BIT(3)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_5                NV_BCRT30_VDPA_SEC_ZONE_5      // BIT(4)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_6                NV_BCRT30_VDPA_SEC_ZONE_6      // BIT(5)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_7                NV_BCRT30_VDPA_SEC_ZONE_7      // BIT(6)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_8                NV_BCRT30_VDPA_SEC_ZONE_8      // BIT(7)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG_SEC_ZONE_9                NV_BCRT30_VDPA_SEC_ZONE_9      // BIT(8)
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP              7:0                            // Control if skip hash verificatioin at certain stages of the image life cycle
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP_NONE         0                              // Don't skip any verification
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP_NVF          BIT(0)                         // Skip hash verification at Nvflash stage
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP_BOOT         BIT(1)                         // Skip hash verification at Boot
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP_LS           BIT(2)                         // Skip hash verification at LS uCode Launch, do we need this? securely patching LS uCode before launching?
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_VERIFY_SKIP_FRTS         BIT(3)                         // Skip hash verification at FRTS, do we need this? securely patching VBIOS image before FRTS?
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_FMT_ATTRIB               8:8
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_FMT_ATTRIB_NORMAL        0                              // formatter is used to describ the areas that covered by hash
#define NV_BCRT30_VDPA_ENTRY_INT_FMT_FLAG1_FMT_ATTRIB_INVERT        1                              // formatter is used to describ the areas that skips the hash coverage


typedef struct {
    NvU32 type;                       /* VBIOS Image type of this entry. */
    NvU32 offset_start;               /* VBIOS image staring offset for this entry */
    NvU32 size;                       /* max block size formatter convers, PCI ROM code type and instance data */
    NvU32 flag;                       /* with algo type, security zone */
    NvU32 flag1;                      /* general purpose flags */
    NvU32 fmt_len;                    // length of format string
    // char* formatter;               /* Formatter string located immediate after BCRT30_VDPA_ENTRY_INT_FMT_BASE_S. String length in fmt_attrib.NV_BCRT30_VDPA_ENTRY_INT_FMT_ATTRIB_FMT_LEN field */
    // char sig_hash[BCRT30_SHA256_SIZE]; // Image Hash/Sig, start of this field is at
                                       // sizeof( BCRT30_VDPA_ENTRY_INT_FMT_BASE_S) +
                                       // REF_VAL( NV_BCRT30_VDPA_ENTRY_INT_FMT_ATTRIB_FMT_LEN, BCRT20_VDPA_ENTRY_INT_FMT_BASE_S.fmt_attrib )
}BCRT30_VDPA_ENTRY_INT_FMT_BASE_S, *BCRT30_VDPA_ENTRY_INT_FMT_BASE_SPTR;

// BCRT30_VDPA_ENTRY_INT_FMT_ENTRY_S is used collect all the information for construction of VDPA with formatter entry
typedef  struct {
    BCRT30_VDPA_ENTRY_INT_FMT_BASE_S vdpa_fmt_entry;
    NvU8                formatter[BCRT30_MAX_FORMATTER_LENGTH];
    char                sig_hash[BCRT30_SHA256_SIZE];
} BCRT30_VDPA_ENTRY_INT_FMT_ENTRY_S, *BCRT30_VDPA_ENTRY_INT_FMT_ENTRY_SPTR;



/* VDPA Table signature, used for flash security  */
// typedef struct {
//     char  vdpa_sig[BCRT20_AES128_SIZE];
// }BCRT20_VDPA_SIG_S, *BCRT20_VDPA_SIG_SPTR;
#define NV_BCRT30_VDPA_SIG_S     BCRT20_VDPA_SIG_S
#define NV_BCRT30_VDPA_SIG_SPTR  BCRT20_VDPA_SIG_SPTR

/* ----------------------------------------------------------------------
   Cert Block Structures and Defines
-------------------------------------------------------------------------*/

#define NV_BCRT30_CERT_CONTROL_HEADER_MAX_SIZE                40

#define NV_BCRT30_CERT_CONTROL_HEADER_VERSION                 31:0
#define NV_BCRT30_CERT_CONTROL_HEADER_VERSION_30              0x030

#define NV_BCRT30_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE       NV_BCRT2X_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE      // 0:0

#define NV_BCRT30_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE       NV_BCRT2X_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE      // 0:0
#define NV_BCRT30_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE_YES   NV_BCRT2X_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE_YES  //   1
#define NV_BCRT30_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE_NO    NV_BCRT2X_CERT_CONTROL_HEADER_FEAT_FRTS_DISABLE_NO   //   0

typedef  struct {
    NvU32    version;            // Version of Cert Block and this structure
    NvU32    size;               // size of this structure
    NvU32    feature_mask;       // specify BIOS Cert feature supported that can not be implied by CTRL Structure Version,  Such as FRTS that roll out before this control structure.
    NvU32    metadata_offset;    // offset of metadata structure. offset starts from start of BIOS Cert block,  or the instance of this header
    NvU32    cert_offset;        // Offset of cert linked list.  offset starts from start of BIOS Cert block,  or the instance of this header
    NvU32    vdpa_offset;        // Offset of VDPA Talbe
    NvU32    size_certblock;     // size of cert block
} BCRT30_CERT_CONTROL_HEADER_S, *BCRT30_CERT_CONTROL_HEADER_SPTR;
//#define NV_BCRT30_CERT_CONTROL_HEADER_S     BCRT2X_CERT_CONTROL_HEADER_S
//#define NV_BCRT30_CERT_CONTROL_HEADER_SPTR  BCRT2X_CERT_CONTROL_HEADER_SPTR

#define  NV_BCRT30_METADATA_HEADER_MAX_SIZE       NV_BCRT2X_METADATA_HEADER_MAX_SIZE       //  64

#define  NV_BCRT30_METADATA_HEADER_VERSION        NV_BCRT2X_METADATA_HEADER_VERSION        // 7:0
#define  NV_BCRT30_METADATA_HEADER_VERSION_VER_1  NV_BCRT2X_METADATA_HEADER_VERSION_VER_1  //   1
//typedef  struct {
//         NvU32    version;           // Metadata header version
//         NvU32    size;              // size of this structure
//         BCRT2X_PROJ_ID_S  proj_id;  // IDs for VBIOS ROM's project,  partner and SESSIONID
//} BCRT2X_METADATA_HEADER_S, *BCRT2X_METADATA_HEADER_SPTR;
#define BCRT30_METADATA_HEADER_S     BCRT2X_METADATA_HEADER_S
#define BCRT30_METADATA_HEADER_SPTR  BCRT2X_METADATA_HEADER_SPTR

// BIOS Cert initial BIOSMOD script signing support

  // X509CERT keyword
  //    <cert_file_name>,   // null ended file name string
  //    <cert format>,      // BIOS Cert Version
  //    <cert flag>         //
#define NV_BCRT30_CERT_FORMAT_RSVD                23:0
#define NV_BCRT30_CERT_FORMAT_MINOR_VER    NV_BCRT20_CERT_FORMAT_CERT20_MINOR_VER   //  27:24        // Cert Minor Version
#define NV_BCRT30_CERT_FORMAT_MINOR_VER_0  NV_BCRT20_CERT_FORMAT_CERT20_MINOR_VER_0 //      0
#define NV_BCRT30_CERT_FORMAT_MINOR_VER_1  NV_BCRT20_CERT_FORMAT_CERT20_MINOR_VER_1 //      1
#define NV_BCRT30_CERT_FORMAT_MINOR_VER_2  NV_BCRT20_CERT_FORMAT_CERT20_MINOR_VER_2 //      2
#define NV_BCRT30_CERT_FORMAT_MAJOR_VER    NV_BCRT20_CERT_FORMAT_CERT20_MAJOR_VER   //  31:28        // Cert Major version,  reserved for after Cert2.0
#define NV_BCRT30_CERT_FORMAT_MAJOR_VER_1  0                                        // Cert1.0  backward compatible with legacy definition
#define NV_BCRT30_CERT_FORMAT_MAJOR_VER_2  8                                        // Cert2.0  backward compatible with legacy definition // BIT(31)       // Used for identify Cert2.0, keep it for legacy code
#define NV_BCRT30_CERT_FORMAT_MAJOR_VER_3  3                                        // Cert3.0

  // SIGNVBIOS keyword
  //     <Vendor PrivKey file name>,  // filename of the private key.  "placeholder" if using key in HSM or signature generated externally.
  //     <Param>,                     // Hash Algo, BIOS Cert Version, Key source
  //     <SigType>                    // Key size, Key Algorithm, Key Type

#define NV_BCRT30_SIGNVBIOS_PRIVKEY_FILENAME_PLACEHOLDER   "placeholder"

#define NV_BCRT30_SIGNVBIOS_PARAM_DIGEST_ALGO           7:0
#define NV_BCRT30_SIGNVBIOS_PARAM_DIGEST_ALGO_DMHash    BCRT_DIGEST_ALGO_DMHash  // BIT(0) Note: Deprecated
#define NV_BCRT30_SIGNVBIOS_PARAM_DIGEST_ALGO_SHA1      BCRT_DIGEST_ALGO_SHA1    // BIT(1) Note: Deprecated
#define NV_BCRT30_SIGNVBIOS_PARAM_DIGEST_ALGO_SHA256    3
#define NV_BCRT30_SIGNVBIOS_PARAM_MINOR_VER             11:8
#define NV_BCRT30_SIGNVBIOS_PARAM_MINOR_VER_0           0
#define NV_BCRT30_SIGNVBIOS_PARAM_MAJOR_VER             15:12
#define NV_BCRT30_SIGNVBIOS_PARAM_MAJOR_VER_LEGACY      0
#define NV_BCRT30_SIGNVBIOS_PARAM_MAJOR_VER_3           3
#define NV_BCRT30_SIGNVBIOS_PARAM_KEY_SOURCE            19:16                    // Signature generating source
#define NV_BCRT30_SIGNVBIOS_PARAM_KEY_SOURCE_LOCAL      0                        // Signature generated using private key stored locally
#define NV_BCRT30_SIGNVBIOS_PARAM_KEY_SOURCE_HSM        1                        // Signature generated using private key stored in HSM.  Note: Use "placeholder" as Priv Key File Name
#define NV_BCRT30_SIGNVBIOS_PARAM_KEY_SOURCE_EXTERNAL   2                        // Signature generated externally. Note: Use "placeholder" as Priv Key File Name


#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_SIZE            NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_SIZE           // 15:0
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_SIZE_256        NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_TYPE_SIZE_256  // 256
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_SIZE_1K         NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_TYPE_SIZE_1K   // 1024
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_SIZE_2K         NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_TYPE_SIZE_2K   // 1024*2
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_SIZE_3K         NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_TYPE_SIZE_3K   // 1024*3
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_ALGO            NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_ALGO           // 23:16
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_ALGO_RSA        NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_ALGO_RSA       //   0      // use value 0 for backward compatibility
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_ALGO_ECC        NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_ALGO_ECC       //   1      // Curve type: prime256v1
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_ALGO_RSAPSS     2                                              // RSA with PSS padding
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE            NV_BCRT20_SIGNVBIOS_SIGTYPE_KEY_TYPE           // 31:24
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_UNDEFINED  0
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_NVD        NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD         // 1  // NVD  Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_NVA        NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA         // 2  // NVA  Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_PP         NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP          // 3  // PP   Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_PD         NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD          // 4  // PD   Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_XOC        NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC         // 5  // XOC  Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_UEFI       NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_UEFI        // 6  // UEFI Key signed security zone or data blob signature
#define NV_BCRT30_SIGNVBIOS_SIGTYPE_KEY_TYPE_IST        NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_IST         // 7  // IST  Key signed security zone or data blob signature


  // SECURITYZONE keyword
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_HASH               NV_BCRT2X_SECURITYZONESELECTION_ALGO_HASH             // 7:0
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_HASH_DMHASH        NV_BCRT2X_SECURITYZONESELECTION_ALGO_HASH_DMHASH      //  1
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_HASH_SHA256        NV_BCRT2X_SECURITYZONESELECTION_ALGO_HASH_SHA256      //  2
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO             NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO           // 15:8
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_AES128      NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO_AES128    //  1
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_RSA1024     NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO_RSA1024   //  2
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_RSA2048     NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO_RSA2048   //  3
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_RSA3072     NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO_RSA3072   //  4
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_ECDSA256    NV_BCRT2X_SECURITYZONESELECTION_ALGO_CRYPTO_ECDSA256  //  5
#define NV_BCRT30_SECURITYZONESELECTION_ALGO_CRYPTO_RSAPSS3072  6

#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT         7:0   //  NV_BCRT2X_SECURITYZONESELECTION_FLAG_KEYSET_INDEX
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_NVD     NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD    // 1  // NVD
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_NVA     NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA    // 2  // NVA
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_PP      NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP     // 3  // PP
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_PD      NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD     // 4  // PD
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_XOC     NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC    // 5  // XOC
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_UEFI    NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_UEFI   // 6  // UEFI
#define NV_BCRT30_SECURITYZONESELECTION_FLAG_KEY_SELECT_IST     NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_IST    // 7  // IST

// Assess this requirement for packing.
//   All structures following are either 32-bit quantities or
//     64-bit quantities following even multiples of 32-bit parameters.
//   These should naturally align under normal circumstances.

// Cert2.0 cert link list support
#define NV_BCRT30_MAX_ALLOWED_CERT_COUNT MAX_ALLOWED_CERT_COUNT  // 50

#define NV_BCRT30_CERT_HEADER_VERSION_1        1      // Reserved for Cert1.0
#define NV_BCRT30_CERT_HEADER_VERSION_2        2

#define NV_BCRT30_CERT_HEADER_CERT_TYPE            NV_BCRT20_CERTBLK_CERT_TYPE               //  15:0
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_INVALID    NV_BCRT20_CERTBLK_CERT_TYPE_INVALID       //     0
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_ROOT       NV_BCRT30_TYPE_CERT_ROOT                  //     1
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_MASTER     NV_BCRT30_TYPE_CERT_MASTER                //     2
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_NVD        NV_BCRT30_TYPE_CERT_NVD                   //     3
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_NVA        NV_BCRT30_TYPE_CERT_NVA                   //     5
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_PP         NV_BCRT30_TYPE_CERT_PP                    //     6
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_PD         NV_BCRT30_TYPE_CERT_PD                    //     7
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_XOC        NV_BCRT30_TYPE_CERT_XOC                   //     8
#define NV_BCRT30_CERT_HEADER_CERT_TYPE_IST        NV_BCRT30_TYPE_CERT_FEATURE_IST           //    16

#define NV_BCRT30_CERT_HEADER_FLAG_FIRST_CERT              BCRT20_FLAG_FIRST_CERT          //  BIT(0)
#define NV_BCRT30_CERT_HEADER_FLAG_LAST_CERT               BCRT20_FLAG_LAST_CERT           //  BIT(1)
#define NV_BCRT30_CERT_HEADER_FLAG_ZBX_SIGNING_CERT        BCRT20_FLAG_ZBX_SIGNING_CERT    //  BIT(2)
#define NV_BCRT30_CERT_HEADER_FLAG_PROJ_ID_PRESENT         BCRT20_FLAG_PROJ_ID_PRESENT     //  BIT(3)
#define NV_BCRT30_CERT_HEADER_FLAG_SYSTEM_MASK             BCRT20_FLAG_SYSTEM_MASK         // ( BCRT20_FLAG_FIRST_CERT | BCRT20_FLAG_LAST_CERT | BCRT20_FLAG_ZBX_SIGNING_CERT )
#define NV_BCRT30_CERT_HEADER_FLAG_CERT_VINTAGE            BCRT20_FLAG_CERT_VINTAGE        //  BIT(31)

// typedef  struct {
//          NvU32    version;            // NV_BCRT30_CERT_HEADER_VERSION_2
//          NvU32    size;               // size of this structure
//          NvU32    prev_cert;          // offset of previous x509 cert. 0 if first one
//          NvU32    next_cert;          // offset of next x509 cert or beginning of next block (hash filed) for the last x509 cert
//          NvU32    cert_type;          // Verdor cert | Master Cert | Feature Cert
//          NvU32    cert_format;        //
//          NvU32    flag;               // Set BCRT20_FLAG_LAST_CERT flag if reached last Cert record.
// } BCRT20_CERT_HEADER;
#define NV_BCRT30_CERT_HEADER  BCRT20_CERT_HEADER

// end of Cert2.0 cert link list support

// signature header
#define NV_BCRT30_SIGNATURE_HEADER_VERSION          BCRT_SIGNATURE_HEADER_VERSION     // 0x1
#define NV_BCRT30_SIGNATURE_HEADER_VERSION_V2       BCRT_SIGNATURE_HEADER_VERSION_V2  // 0x2
#define NV_BCRT30_SIGNATURE_HEADER_VERSION_V3       3

#define NV_BCRT30_SIG_HEADER_ALGO_HASH              NV_BCRT20_SIG_HEADER_ALGO_HASH                //  7:0     // Hash used for signature of this block
#define NV_BCRT30_SIG_HEADER_ALGO_HASH_DMHASH       NV_BCRT20_SIG_HEADER_ALGO_HASH_DMHASH         //   1
#define NV_BCRT30_SIG_HEADER_ALGO_HASH_SHA256       NV_BCRT20_SIG_HEADER_ALGO_HASH_SHA256         //   2
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO            NV_BCRT20_SIG_HEADER_ALGO_CRYPTO              // 15:8
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_AES        NV_BCRT20_SIG_HEADER_ALGO_CRYPTO_AES          //   1
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSA1024    NV_BCRT20_SIG_HEADER_ALGO_CRYPTO_RSA1024      //   2
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSA2048    NV_BCRT20_SIG_HEADER_ALGO_CRYPTO_RSA2048      //   3
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSA3072    NV_BCRT20_SIG_HEADER_ALGO_CRYPTO_RSA3072      //   4
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_ECC256     NV_BCRT20_SIG_HEADER_ALGO_CRYPTO_ECC256       //   5
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSAPSS2048 6
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSAPSS3072 7
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_RSAPSS4096 8
#define NV_BCRT30_SIG_HEADER_ALGO_CRYPTO_AES256     9

#define NV_BCRT30_SIG_HEADER_FLAG_RSVD0                      4:0     // Deprecated flags from previous BIOS Cert versions. Reserved for new uses
#define NV_BCRT30_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE         NV_BCRT20_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE        // 5:5     // Indicate there is another signature behind this signature
#define NV_BCRT30_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE_NO      NV_BCRT20_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE_NO     //  0      // No,   The signature is the last one
#define NV_BCRT30_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE_YES     NV_BCRT20_SIG_HEADER_FLAG_NEXT_SIG_AVAILABLE_YES    //  1      // Yes,  there is signature behind this signature
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE                   31:8    // Security Zone for this signature.
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_0                 NV_BCRT30_VDPA_SEC_ZONE_0      //     0
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_1                 NV_BCRT30_VDPA_SEC_ZONE_1      // BIT(0)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_2                 NV_BCRT30_VDPA_SEC_ZONE_2      // BIT(1)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_3                 NV_BCRT30_VDPA_SEC_ZONE_3      // BIT(2)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_4                 NV_BCRT30_VDPA_SEC_ZONE_4      // BIT(3)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_5                 NV_BCRT30_VDPA_SEC_ZONE_5      // BIT(4)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_6                 NV_BCRT30_VDPA_SEC_ZONE_6      // BIT(5)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_7                 NV_BCRT30_VDPA_SEC_ZONE_7      // BIT(6)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_8                 NV_BCRT30_VDPA_SEC_ZONE_8      // BIT(7)
#define NV_BCRT30_SIG_HEADER_FLAG_SEC_ZONE_9                 NV_BCRT30_VDPA_SEC_ZONE_9      // BIT(8)

#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT                7:0     // Used to find correct public key for the PKC signature in the list of cert. Also can be used to enforce signing policy
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_UNDEFINED      0
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_NVD            NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD              // 1  // NVD  Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_NVA            NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA              // 2  // NVA  Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_PP             NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP               // 3  // PP   Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_PD             NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD               // 4  // PD   Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_XOC            NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC              // 5  // XOC  Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_UEFI           NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_UEFI             // 6  // UEFI Key signed security zone or data blob signature
#define NV_BCRT30_SIG_HEADER_FLAG1_KEY_SELECT_IST            NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_IST              // 7  // IST  Key signed security zone or data blob signature
#define IS_VENDOR_KEY( x )                                   ( ( (x) == NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVD) || \
                                                               ( (x) == NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_NVA) || \
                                                               ( (x) == NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PP) || \
                                                               ( (x) == NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_PD) || \
                                                               ( (x) == NV_BCRT30_VDPA_SEC_ZONE_KEY_SELECT_XOC) \
                                                             )

#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_LOCATION              11:8   // location of the signature presented by this signature header structure
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_LOCATION_LOCAL           0   // Signature located right after this header structure
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_LOCATION_DATA_BLOB       1   // Signature located within the data blob of this security zone. DIRT ID of VDPA entry should be used to
                                                                    // indicate the data blob type, and method for parsing and verification. i.e. UEFI
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_SOURCE               19:16   // Signature generating source
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_SOURCE_LOCAL         0       // Signature generated using private key stored locally
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_SOURCE_HSM           1       // Signature generated using private key stored in HSM
#define NV_BCRT30_SIG_HEADER_FLAG1_SIG_SOURCE_EXTERNAL      2       // Signature generated externally.  ( BIOSMOD is not used to sign the signature )

typedef  struct {
    NvU32    version;
    NvU32    size;               // size of this structure
    NvU32    algo;               // Hash/Crypto used for the signature that controlled by this header
    Nv64     timestamp;          // The timestamp of the cert block generating with seconds elapse since 1970 Jan 1.
    NvU32    flag;               // security zone, PKC key index if used, and etc.
    NvU32    flag1;
} BCRT30_SIGNATURE_HEADER_V3;        //BCRT20_SIGNATURE_HEADER_V2

typedef struct {
    BCRT30_SIGNATURE_HEADER_V3  sigheader;
    NvU8                        sig[BCRT30_RSA3K_SIG_SIZE];
} BCRT30_RSAPSS3K_SIG_STRUCT_S, *BCRT30_RSAPSS3K_SIG_STRUCT_SPTR;
// BCRT2X_LS_AES128_SIG_STRUCT_S, *BCRT2X_LS_AES128_SIG_STRUCT_SPTR;


#if defined(NV_FALCON) || defined(GCC_FALCON)
#pragma pack()
#else
#pragma pack(pop)
#endif

#endif    // __CERT30_H__INCLUDED_
