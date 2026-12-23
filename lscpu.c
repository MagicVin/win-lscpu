#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>
#include <intrin.h>

#pragma intrinsic(__cpuid)
#pragma intrinsic(__cpuidex)
#pragma intrinsic(_xgetbv)

/*
 * CPU feature information
 */
typedef struct {
    /* CPU basic features */
    int sse;
    int sse2;
    int sse3;
    int ssse3;
    int sse41;
    int sse42;
    int aes;

    /* AVX */
    int avx;
    int fma;
    int avx2;

    /* BMI */
    int bmi1;
    int bmi2;

    /* AVX-512 */
    int avx512f;
    int avx512dq;
    int avx512cd;
    int avx512bw;
    int avx512vl;

    /* Cryptographic instructions */
    int vaes;
    int vpclmulqdq;
    int sha;

    /* XSAVE */
    int xsave;
    int osxsave;
    int xsaves;

    /* XSTATE */
    uint64_t xcr0;
    uint64_t xstate_supported;
    uint64_t xstate_enabled;

    /* OS usability */
    int avx_usable;
    int fma_usable;
    int avx2_usable;

    int avx512f_usable;
    int avx512dq_usable;
    int avx512cd_usable;
    int avx512bw_usable;
    int avx512vl_usable;

    int vaes_usable;
    int vpclmulqdq_usable;

} CPU_FEATURES;


/*
 * CPUID wrapper
 */
static void cpuid(
    int leaf,
    int subleaf,
    int *eax,
    int *ebx,
    int *ecx,
    int *edx)
{
    int r[4];

    __cpuidex(r, leaf, subleaf);

    *eax = r[0];
    *ebx = r[1];
    *ecx = r[2];
    *edx = r[3];
}


/*
 * Get bit
 */
static int get_bit(uint32_t value, int bit)
{
    return (int)((value >> bit) & 1U);
}


/*
 * Print feature
 */
static void print_feature(const char *name, int supported)
{
    printf("%-20s : %s\n",
        name,
        supported ? "Yes" : "No");
}


/*
 * Print 64-bit hexadecimal value
 */
static void print_hex64(const char *name, uint64_t value)
{
    printf("%-20s : 0x%016llX\n",
        name,
        (unsigned long long)value);
}


/*
 * Get maximum CPUID leaves
 */
static void get_max_cpuid(
    uint32_t *max_basic,
    uint32_t *max_extended)
{
    int r[4];

    __cpuid(r, 0);

    *max_basic = (uint32_t)r[0];

    __cpuid(r, (int)0x80000000);

    *max_extended = (uint32_t)r[0];
}


/*
 * Get CPU vendor
 *
 * EBX + EDX + ECX
 */
static void get_cpu_vendor(char *vendor)
{
    int eax, ebx, ecx, edx;

    cpuid(0, 0, &eax, &ebx, &ecx, &edx);

    memcpy(vendor, &ebx, 4);
    memcpy(vendor + 4, &edx, 4);
    memcpy(vendor + 8, &ecx, 4);

    vendor[12] = '\0';
}


/*
 * Get CPU brand
 *
 * Extended CPUID:
 * 0x80000002
 * 0x80000003
 * 0x80000004
 */
static void get_cpu_brand(
    char *brand,
    uint32_t max_extended)
{
    int r[4];

    memset(brand, 0, 49);

    if (max_extended < 0x80000004) {
        strcpy(brand, "Unknown");
        return;
    }

    for (int i = 0; i < 3; i++) {

        __cpuid(r, (int)(0x80000002U + (uint32_t)i));

        memcpy(brand + i * 16, r, 16);
    }

    brand[48] = '\0';
}


/*
 * Decode CPU Family / Model / Stepping
 */
static void get_cpu_signature(
    uint32_t signature,
    int *family,
    int *model,
    int *stepping)
{
    int base_family;
    int base_model;
    int ext_family;
    int ext_model;

    base_family = (signature >> 8) & 0xF;
    base_model = (signature >> 4) & 0xF;

    ext_family = (signature >> 20) & 0xFF;
    ext_model = (signature >> 16) & 0xF;

    *stepping = signature & 0xF;

    *family = base_family;
    *model = base_model;

    if (base_family == 0xF) {
        *family += ext_family;
    }

    if (base_family == 0x6 || base_family == 0xF) {
        *model += (ext_model << 4);
    }
}


/*
 * Detect CPU features
 */
static void detect_cpu_features(
    CPU_FEATURES *f,
    uint32_t max_basic)
{
    int eax, ebx, ecx, edx;

    memset(f, 0, sizeof(*f));

    /*
     * CPUID Leaf 1
     */
    if (max_basic >= 1) {

        cpuid(1, 0, &eax, &ebx, &ecx, &edx);

        f->sse     = get_bit((uint32_t)edx, 25);
        f->sse2    = get_bit((uint32_t)edx, 26);

        f->sse3    = get_bit((uint32_t)ecx, 0);
        f->ssse3   = get_bit((uint32_t)ecx, 9);
        f->sse41   = get_bit((uint32_t)ecx, 19);
        f->sse42   = get_bit((uint32_t)ecx, 20);

        f->aes     = get_bit((uint32_t)ecx, 25);

        f->xsave   = get_bit((uint32_t)ecx, 26);
        f->osxsave = get_bit((uint32_t)ecx, 27);

        f->avx     = get_bit((uint32_t)ecx, 28);
        f->fma     = get_bit((uint32_t)ecx, 12);
    }

    /*
     * CPUID Leaf 7
     */
    if (max_basic >= 7) {

        cpuid(7, 0, &eax, &ebx, &ecx, &edx);

        /*
         * Leaf 7 Subleaf 0
         */
        f->bmi1 = get_bit((uint32_t)ebx, 3);
        f->avx2 = get_bit((uint32_t)ebx, 5);
        f->bmi2 = get_bit((uint32_t)ebx, 8);

        f->avx512f  = get_bit((uint32_t)ebx, 16);
        f->avx512dq = get_bit((uint32_t)ebx, 17);
        f->avx512cd = get_bit((uint32_t)ebx, 28);
        f->sha      = get_bit((uint32_t)ebx, 29);
        f->avx512bw = get_bit((uint32_t)ebx, 30);
        f->avx512vl = get_bit((uint32_t)ebx, 31);

        f->vaes       = get_bit((uint32_t)ecx, 9);
        f->vpclmulqdq = get_bit((uint32_t)ecx, 10);
    }

    /*
     * CPUID Leaf 0xD
     *
     * XSAVE / XSTATE information
     */
    if (max_basic >= 0xD && f->xsave) {

        /*
         * Subleaf 0:
         * XCR0 supported state components
         */
        cpuid(0xD, 0, &eax, &ebx, &ecx, &edx);

        f->xstate_supported =
            ((uint64_t)(uint32_t)edx << 32) |
            (uint32_t)eax;

        /*
         * Subleaf 1:
         * XSAVE feature flags
         */
        cpuid(0xD, 1, &eax, &ebx, &ecx, &edx);

        f->xsaves = get_bit((uint32_t)eax, 3);
    }

    /*
     * XGETBV
     *
     * Only execute when OSXSAVE is set.
     */
    if (f->xsave && f->osxsave) {

        f->xcr0 = _xgetbv(0);

        f->xstate_enabled = f->xcr0;
    }

    /*
     * AVX requires:
     *
     * XCR0 bit 1: XMM
     * XCR0 bit 2: YMM
     */
    int avx_state_enabled =
        ((f->xcr0 & 0x6) == 0x6);

    f->avx_usable =
        f->avx &&
        f->osxsave &&
        avx_state_enabled;

    f->fma_usable =
        f->fma &&
        f->avx_usable;

    f->avx2_usable =
        f->avx2 &&
        f->avx_usable;

    /*
     * AVX-512 requires:
     *
     * XCR0 bit 1: XMM
     * XCR0 bit 2: YMM
     * XCR0 bit 5: OPMASK
     * XCR0 bit 6: ZMM_Hi256
     * XCR0 bit 7: Hi16_ZMM
     */
    int avx512_state_enabled =
        ((f->xcr0 & 0xE6) == 0xE6);

    f->avx512f_usable =
        f->avx512f &&
        f->avx_usable &&
        avx512_state_enabled;

    f->avx512dq_usable =
        f->avx512dq &&
        f->avx512f_usable;

    f->avx512cd_usable =
        f->avx512cd &&
        f->avx512f_usable;

    f->avx512bw_usable =
        f->avx512bw &&
        f->avx512f_usable;

    f->avx512vl_usable =
        f->avx512vl &&
        f->avx512f_usable;

    /*
     * VAES / VPCLMULQDQ use AVX state.
     */
    f->vaes_usable =
        f->vaes &&
        f->avx_usable;

    f->vpclmulqdq_usable =
        f->vpclmulqdq &&
        f->avx_usable;
}


/*
 * Print CPU basic information
 */
static void print_cpu_info(void)
{
    char vendor[13] = { 0 };
    char brand[49] = { 0 };

    int eax, ebx, ecx, edx;

    uint32_t max_basic;
    uint32_t max_extended;

    get_max_cpuid(&max_basic, &max_extended);

    get_cpu_vendor(vendor);

    get_cpu_brand(brand, max_extended);

    int family = 0;
    int model = 0;
    int stepping = 0;

    uint32_t signature = 0;

    uint32_t cpuid_logical_processors = 0;

    if (max_basic >= 1) {

        cpuid(1, 0, &eax, &ebx, &ecx, &edx);

        signature = (uint32_t)eax;

        cpuid_logical_processors =
            ((uint32_t)ebx >> 16) & 0xFF;
    }

    get_cpu_signature(
        signature,
        &family,
        &model,
        &stepping);

    /*
     * Windows active logical processors
     */
    DWORD windows_logical_processors =
        GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);

    printf("\n");
    printf("========================================\n");
    printf("           CPU INFORMATION\n");
    printf("========================================\n");

    printf("%-20s : %s\n", "Vendor", vendor);
    printf("%-20s : %s\n", "Brand", brand);

    printf("%-20s : %d (0x%X)\n",
        "Family", family, family);

    printf("%-20s : %d (0x%X)\n",
        "Model", model, model);

    printf("%-20s : %d (0x%X)\n",
        "Stepping", stepping, stepping);

    printf("%-20s : %lu\n",
        "Windows CPUs",
        (unsigned long)windows_logical_processors);

    printf("%-20s : %u\n",
        "CPUID Logical CPUs",
        (unsigned int)cpuid_logical_processors);

    printf("%-20s : 0x%X\n",
        "Max Basic Leaf", max_basic);

    printf("%-20s : 0x%X\n",
        "Max Extended Leaf", max_extended);


    /*
     * Detect features
     */
    CPU_FEATURES f;

    detect_cpu_features(&f, max_basic);


    /*
     * CPU hardware features
     */
    printf("\n");
    printf("========================================\n");
    printf("        CPU INSTRUCTION SETS\n");
    printf("========================================\n");

    print_feature("SSE", f.sse);
    print_feature("SSE2", f.sse2);
    print_feature("SSE3", f.sse3);
    print_feature("SSSE3", f.ssse3);
    print_feature("SSE4.1", f.sse41);
    print_feature("SSE4.2", f.sse42);

    print_feature("AES", f.aes);

    print_feature("AVX", f.avx);
    print_feature("FMA", f.fma);
    print_feature("AVX2", f.avx2);

    print_feature("BMI1", f.bmi1);
    print_feature("BMI2", f.bmi2);

    print_feature("AVX512F", f.avx512f);
    print_feature("AVX512DQ", f.avx512dq);
    print_feature("AVX512CD", f.avx512cd);
    print_feature("AVX512BW", f.avx512bw);
    print_feature("AVX512VL", f.avx512vl);

    print_feature("VAES", f.vaes);
    print_feature("VPCLMULQDQ", f.vpclmulqdq);
    print_feature("SHA", f.sha);


    /*
     * XSAVE / XSTATE
     */
    printf("\n");
    printf("========================================\n");
    printf("          XSAVE INFORMATION\n");
    printf("========================================\n");

    print_feature("XSAVE", f.xsave);
    print_feature("OSXSAVE", f.osxsave);
    print_feature("XSAVES", f.xsaves);

    print_hex64("XCR0", f.xcr0);

    print_hex64("XSTATE Supported", f.xstate_supported);
    print_hex64("XSTATE Enabled", f.xstate_enabled);


    /*
     * CPU feature usability
     */
    printf("\n");
    printf("========================================\n");
    printf("        CPU FEATURE USABILITY\n");
    printf("========================================\n");

    print_feature("AVX Usable", f.avx_usable);
    print_feature("FMA Usable", f.fma_usable);
    print_feature("AVX2 Usable", f.avx2_usable);

    print_feature("AVX512F Usable", f.avx512f_usable);
    print_feature("AVX512DQ Usable", f.avx512dq_usable);
    print_feature("AVX512CD Usable", f.avx512cd_usable);
    print_feature("AVX512BW Usable", f.avx512bw_usable);
    print_feature("AVX512VL Usable", f.avx512vl_usable);

    print_feature("VAES Usable", f.vaes_usable);
    print_feature("VPCLMULQDQ Usable", f.vpclmulqdq_usable);

    printf("\n");
}


int main(void)
{
    print_cpu_info();

    return 0;
}
