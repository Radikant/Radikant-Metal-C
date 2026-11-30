/*
 * Checks only the functions touched by the deprecated-API cleanup:
 *   - mtDeviceSupportsFeatureSet   (feature set -> GPU family mapping)
 *   - mtNewLibraryWithFile         (loads through a file URL, returns the NSError)
 *   - mtArgumentDescriptorAccessSet / mtArgumentAccess
 *   - mtNewComputePipelineStateWithFunctionReflection + mtArgument* accessors
 *                                  (MTLBinding based; reflection returned via out-param)
 *   - mtSampleCount                (now sets rasterSampleCount)
 *   - mtNewArgumentEncoderWithBufferIndexReflectionFromFunction
 *                                  (encoder still created, reflection out-param NULLed)
 *
 * Needs a Metal device; prints SKIP and exits 0 if there is none.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cmt/cmt.h>

static int failures = 0;

#define CHECK(cond) do { \
  if (!(cond)) { printf("FAIL  %s:%d  %s\n", __FILE__, __LINE__, #cond); failures++; } \
} while (0)

static const char *kernel_src =
  "#include <metal_stdlib>\n"
  "using namespace metal;\n"
  "kernel void k(device float *out [[buffer(0)]], uint i [[thread_position_in_grid]]) { out[i] = 1.0; }\n";

int main(void) {
  MtDevice *dev = mtCreateSystemDefaultDevice();
  if (!dev) { /* same fallback the renderer uses */
    MtDevice **all = mtCopyAllDevices();
    if (all && all[0]) dev = all[0];
    free(all);
  }
  if (!dev) {
    printf("SKIP  no Metal device\n");
    return 0;
  }

  /* feature sets: every macOS set maps to Mac2; unknown values are unsupported */
  bool mac2 = mtDeviceSupportsFamily(dev, MtGPUFamilyMac2);
  CHECK(mtDeviceSupportsFeatureSet(dev, MtFeatureSet_macOS_GPUFamily1_v1) == mac2);
  CHECK(mtDeviceSupportsFeatureSet(dev, MtFeatureSet_macOS_GPUFamily1_v4) == mac2);
  CHECK(mtDeviceSupportsFeatureSet(dev, MtFeatureSet_macOS_GPUFamily2_v1) == mac2);
  CHECK(!mtDeviceSupportsFeatureSet(dev, (MtFeatureSet)99999));

  /* library from file: a missing file must fail cleanly and report the error */
  CHECK(mtNewLibraryWithFile(dev, "/nonexistent/none.metallib", NULL) == NULL);
  NsError *ferr = NULL;
  CHECK(mtNewLibraryWithFile(dev, "/nonexistent/none.metallib", &ferr) == NULL);
  CHECK(ferr != NULL);

  /* sample count: just must not crash on a real descriptor */
  MtRenderDesc *rd = mtNewRenderPipeline(MtPixelFormatBGRA8Unorm);
  CHECK(rd != NULL);
  if (rd) { mtSampleCount(rd, 4); mtRelease(rd); }

  /* argument descriptor: setting access must not touch index */
  MtArgumentDescriptor *ad = mtNewArgumentDescriptor();
  CHECK(ad != NULL);
  if (ad) {
    mtArgumentDescriptorIndexSet(ad, 3);
    mtArgumentDescriptorAccessSet(ad, MtArgumentAccessWriteOnly);
    CHECK(mtArgumentDescriptorAccess(ad) == MtArgumentAccessWriteOnly);
    CHECK(mtArgumentDescriptorIndex(ad) == 3);
    mtRelease(ad);
  }

  /* argument encoder with reflection out-param */
  NsError *err = NULL;
  MtLibrary *lib = mtNewLibraryWithSource(dev, (char *)kernel_src, NULL, &err);
  CHECK(lib != NULL);
  if (lib) {
    MtFunction *fn = mtNewFunctionWithName(lib, "k");
    CHECK(fn != NULL);
    if (fn) {
      /* pipeline reflection: one buffer argument "out" at index 0 */
      MtComputePipelineReflection *refl = NULL;
      NsError *perr = NULL;
      MtComputePipelineState *ps = mtNewComputePipelineStateWithFunctionReflection(
        dev, fn, MtPipelineOptionArgumentInfo | MtPipelineOptionBufferTypeInfo, &refl, &perr);
      CHECK(ps != NULL);
      CHECK(refl != NULL);
      if (refl) {
        MtArgument **args = (MtArgument **)mtComputePipelinereflectionArguments(refl);
        CHECK(args != NULL && args[0] != NULL && args[1] == NULL);
        if (args && args[0]) {
          MtArgument *a = args[0];
          CHECK(strcmp(mtArgumentName(a), "out") == 0);
          CHECK(mtArgumentType(a) == MtArgumentTypeBuffer);
          CHECK(mtArgumentIndex(a) == 0);
          CHECK(mtArgumentActive(a));
          CHECK(mtArgumentAccess(a) == MtArgumentAccessReadWrite); /* non-const device float* */
          CHECK(mtArgumentBufferDataSize(a) == sizeof(float));
          /* accessors for other binding types return 0, they must not crash */
          CHECK(mtArgumentArrayLength(a) == 0);
          CHECK(mtArgumentThreadgroupMemoryAlignment(a) == 0);
          CHECK(mtArgumentThreadgroupMemoryDataSize(a) == 0);
        }
        free(args);
      }

      void *enc_refl = (void *)0x1;
      /* a plain buffer argument is not an argument buffer, so the encoder may be
       * NULL; what matters is the call is safe and clears the out-param */
      MtArgumentEncoder *enc =
        mtNewArgumentEncoderWithBufferIndexReflectionFromFunction(fn, 0, &enc_refl);
      CHECK(enc_refl == NULL);
      if (enc) mtRelease(enc);
      /* NULL out-param is allowed */
      enc = mtNewArgumentEncoderWithBufferIndexReflectionFromFunction(fn, 0, NULL);
      if (enc) mtRelease(enc);
      mtRelease(fn);
    }
    mtRelease(lib);
  }

  printf(failures ? "FAILED (%d)\n" : "OK\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
