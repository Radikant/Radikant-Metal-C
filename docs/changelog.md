# Changelog

## Unreleased

### Fixed
- Removed all `-Wdeprecated-declarations` warnings by moving to the current Metal APIs:
  - `mtSampleCount` uses `rasterSampleCount`.
  - `mtNewLibraryWithFile` loads through `newLibraryWithURL:`.
  - `mtDeviceSupportsFeatureSet` is implemented with `supportsFamily:`. Every macOS
    feature set maps to `MtGPUFamilyMac2`; `MtFeatureSet_macOS_ReadWriteTextureTier2`
    checks the device's read/write texture tier; unknown values return `false`.
  - The `mtArgument*` accessors and `mtComputePipelinereflectionArguments` use
    `MTLBinding` (via `bindings`) instead of `MTLArgument`. An `MtArgument` is now an
    `MTLBinding`; accessors that do not apply to the binding type return 0 / `NULL`.
  - `mtArgumentDescriptorAccessSet` casts to `MTLBindingAccess`.
- `mtRenderCommandEncoderSetTextureAtIndex` called `-setTexture:atIndex:`, which
  `MTLRenderCommandEncoder` does not implement. It now binds the texture to both the
  vertex and fragment stages.

- `mtArgumentDescriptorAccessSet` wrote the access value into the descriptor's `index`
  (`setIndex:`) instead of its `access`. It now calls `setAccess:`.
- `mtArgumentAccess` was declared in `cmt/reflection/argument.h` but never defined, so
  calling it failed to link. It is now implemented.

### Changed
- **Public headers:** `NsError`, `MtComputePipelineReflection` and
  `MtRenderPipelineReflection` are now opaque `void` types like the other handles
  (e.g. `MtDevice`), instead of `void *` typedefs. Parameters and results declared as
  `NsError *` etc. were effectively `void **` and did not match the Objective-C
  objects they carry. Pointer sizes and the ABI are unchanged. Code that declared a
  bare `NsError x` / `MtComputePipelineReflection x` must use `NsError *x`.
- `mtNewArgumentEncoderWithBufferIndexReflectionFromFunction` still creates the
  encoder, but the `reflection` out-parameter is now set to `NULL`: the underlying
  `-newArgumentEncoderWithBufferIndex:reflection:` is deprecated and has no
  replacement that returns reflection from an `MTLFunction`.

### Breaking (public API)
- Error out-parameters are now `NsError **`, like `mtNewLibraryWithSource` already was and
  like `NS::Error **` in metal-cpp. Metal's error is now returned to the caller instead of
  being dropped. Affected: `mtNewLibraryWithFile`, `mtNewFunctionWithNameConstantValues`,
  `mtNewRenderState`, `mtNewComputePipelineStateWithFunction`,
  `mtNewComputePipelineStateWithFunctionReflection`,
  `mtNewComputePipelineStateWithDescriptor`.
  Migrate `mtNewRenderState(dev, desc, err)` to `mtNewRenderState(dev, desc, &err)`.
  Passing `NULL` is still allowed. Previously-compiling calls that pass an `NsError *`
  value will now write through it, so pass the address of your `NsError *` variable.
- The `reflection` parameter of `mtNewComputePipelineStateWithFunctionReflection` and
  `mtNewComputePipelineStateWithDescriptor` is now `MtComputePipelineReflection **`. The
  reflection object Metal creates is returned through it (previously it was lost). Use it
  with `mtComputePipelinereflectionArguments`.
- `mtNewLibraryWithSource` no longer crashes when `error` is `NULL`.
