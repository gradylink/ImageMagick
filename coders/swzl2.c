#include "MagickCore/studio.h"
#include "MagickCore/blob.h"
#include "MagickCore/blob-private.h"
#include "MagickCore/cache.h"
#include "MagickCore/exception-private.h"
#include "MagickCore/image.h"
#include "MagickCore/image-private.h"
#include "MagickCore/list.h"
#include "MagickCore/magick.h"
#include "MagickCore/memory_.h"
#include "MagickCore/monitor.h"
#include "MagickCore/monitor-private.h"
#include "MagickCore/pixel-accessor.h"
#include "MagickCore/quantum-private.h"
#include "MagickCore/static.h"
#include "MagickCore/string_.h"
#include "MagickCore/module.h"
#include "coders/coders-private.h"

static MagickBooleanType WriteSWZL2Image(const ImageInfo *, Image *,
                                         ExceptionInfo *);

/*
 * ReadSWZL2Image: Decodes .swzl2 files
 */
static Image *ReadSWZL2Image(const ImageInfo *image_info,
                             ExceptionInfo *exception) {
  Image *image;
  unsigned char magic[2];
  unsigned char flags;
  unsigned int width;
  MagickBooleanType status;
  ssize_t y;

  image = AcquireImage(image_info, exception);
  status = OpenBlob(image_info, image, ReadBinaryBlobMode, exception);
  if (status == MagickFalse)
    return (DestroyImageList(image));

  if (ReadBlob(image, 2, magic) != 2 || magic[0] != 'S' || magic[1] != 'M')
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");

  flags = (unsigned char)ReadBlobByte(image);

  width = ReadBlobLSBLong(image);

  MagickOffsetType current_pos = TellBlob(image);
  MagickOffsetType file_size = GetBlobSize(image);
  size_t bytes_per_pixel = (flags & 0x01) ? 4 : 3;
  size_t total_pixels = (size_t)(file_size - current_pos) / bytes_per_pixel;

  if (width == 0 || total_pixels % width != 0)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");

  image->columns = width;
  image->rows = total_pixels / width;
  image->alpha_trait = (flags & 0x01) ? BlendPixelTrait : UndefinedPixelTrait;

  status = SetImageExtent(image, image->columns, image->rows, exception);
  if (status == MagickFalse)
    return (DestroyImageList(image));

  for (y = 0; y < (ssize_t)image->rows; y++) {
    Quantum *q =
        QueueAuthenticPixels(image, 0, y, image->columns, 1, exception);
    if (q == (Quantum *)NULL)
      break;

    for (ssize_t x = 0; x < (ssize_t)image->columns; x++) {
      unsigned char pixels[4];
      if (ReadBlob(image, bytes_per_pixel, pixels) != (ssize_t)bytes_per_pixel)
        break;

      SetPixelRed(image, ScaleCharToQuantum(pixels[0]), q);
      SetPixelGreen(image, ScaleCharToQuantum(pixels[1]), q);
      SetPixelBlue(image, ScaleCharToQuantum(pixels[2]), q);
      if (image->alpha_trait != UndefinedPixelTrait)
        SetPixelAlpha(image, ScaleCharToQuantum(pixels[3]), q);

      q += GetPixelChannels(image);
    }
    if (SyncAuthenticPixels(image, exception) == MagickFalse)
      break;
  }

  (void)CloseBlob(image);
  return GetFirstImageInList(image);
}

/*
 * WriteSWZL2Image: Encodes to .swzl2
 */
static MagickBooleanType WriteSWZL2Image(const ImageInfo *image_info,
                                         Image *image,
                                         ExceptionInfo *exception) {
  MagickBooleanType status;
  ssize_t y;

  status = OpenBlob(image_info, image, WriteBinaryBlobMode, exception);
  if (status == MagickFalse)
    return status;

  (void)WriteBlob(image, 2, (unsigned char *)"SM");
  (void)WriteBlobByte(
      image, (image->alpha_trait != UndefinedPixelTrait) ? 0x01 : 0x00);
  (void)WriteBlobLSBLong(image, (unsigned int)image->columns);

  for (y = 0; y < (ssize_t)image->rows; y++) {
    const Quantum *p =
        GetVirtualPixels(image, 0, y, image->columns, 1, exception);
    if (p == (const Quantum *)NULL)
      break;

    for (ssize_t x = 0; x < (ssize_t)image->columns; x++) {
      (void)WriteBlobByte(image, ScaleQuantumToChar(GetPixelRed(image, p)));
      (void)WriteBlobByte(image, ScaleQuantumToChar(GetPixelGreen(image, p)));
      (void)WriteBlobByte(image, ScaleQuantumToChar(GetPixelBlue(image, p)));
      if (image->alpha_trait != UndefinedPixelTrait)
        (void)WriteBlobByte(image, ScaleQuantumToChar(GetPixelAlpha(image, p)));

      p += GetPixelChannels(image);
    }
  }

  (void)CloseBlob(image);
  return MagickTrue;
}

/*
  Register the Coder
*/
ModuleExport size_t RegisterSWZL2Image(void) {
  MagickInfo *entry;
  entry = AcquireMagickInfo("SWZL2", "SWZL2", "Swizzle Magic v2");
  entry->decoder = (DecodeImageHandler *)ReadSWZL2Image;
  entry->encoder = (EncodeImageHandler *)WriteSWZL2Image;
  (void)RegisterMagickInfo(entry);
  return (MagickImageCoderSignature);
}

ModuleExport void UnregisterSWZL2Image(void) {
  (void)UnregisterMagickInfo("SWZL2");
}
