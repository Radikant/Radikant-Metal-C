/*
 * Copyright (c), Recep Aslantas.
 * MIT License (MIT), http://opensource.org/licenses/MIT
 */

#include "impl/common.h"
#include "cmt/reflection/argument.h"

/*
 * MTLArgument is deprecated (macOS 13 / iOS 16) in favour of the MTLBinding
 * protocol family. An MtArgument is now an id<MTLBinding>. MTLArgument returned
 * 0/nil for properties that do not apply to its type; the binding subtypes only
 * implement their own properties, so each accessor checks the binding type first
 * to keep that behaviour (and avoid sending an unknown selector).
 */
static inline bool
mtBindingIs(MtArgument *arg, MTLBindingType type) {
	return [(id<MTLBinding>)arg type] == type;
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
const char*
mtArgumentName(MtArgument *arg)  {
	return Cstring([(id<MTLBinding>)arg name]);
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
bool
mtArgumentActive(MtArgument *arg)  {
	return [(id<MTLBinding>)arg isUsed];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
NsUInteger
mtArgumentIndex(MtArgument *arg)  {
	return [(id<MTLBinding>)arg index];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
MtArgumentType
mtArgumentType(MtArgument *arg)  {
	return (MtArgumentType)[(id<MTLBinding>)arg type];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
MtArgumentAccess
mtArgumentAccess(MtArgument *arg)  {
	return (MtArgumentAccess)[(id<MTLBinding>)arg access];
}

// Buffer
MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
NsUInteger
mtArgumentBufferAlignment(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeBuffer)) return 0;
	return [(id<MTLBufferBinding>)arg bufferAlignment];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
NsUInteger
mtArgumentBufferDataSize(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeBuffer)) return 0;
	return [(id<MTLBufferBinding>)arg bufferDataSize];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
MtDataType
mtArgumentBufferDataType(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeBuffer)) return (MtDataType)0;
	return (MtDataType)[(id<MTLBufferBinding>)arg bufferDataType];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
MtStructType*
mtArgumentBufferStructType(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeBuffer)) return NULL;
	return [(id<MTLBufferBinding>)arg bufferStructType];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.13), mt_ios(11.0))
MtPointerType*
mtArgumentBufferPointerType(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeBuffer)) return NULL;
	return [(id<MTLBufferBinding>)arg bufferPointerType];
}

// Array
MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.13), mt_ios(10.0))
NsUInteger
mtArgumentArrayLength(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeTexture)) return 0;
	return [(id<MTLTextureBinding>)arg arrayLength];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
NsUInteger
mtArgumentThreadgroupMemoryAlignment(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeThreadgroupMemory)) return 0;
	return [(id<MTLThreadgroupBinding>)arg threadgroupMemoryAlignment];
}

MT_EXPORT
MT_API_AVAILABLE(mt_macos(10.11), mt_ios(8.0))
NsUInteger
mtArgumentThreadgroupMemoryDataSize(MtArgument *arg) {
	if (!mtBindingIs(arg, MTLBindingTypeThreadgroupMemory)) return 0;
	return [(id<MTLThreadgroupBinding>)arg threadgroupMemoryDataSize];
}
