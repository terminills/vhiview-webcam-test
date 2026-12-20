/*
    Copyright (C) 2026, The AROS Development Team. All rights reserved.

    Shared by VHITV, vhiview and VHIProbe: find the camera's VHI driver, name VHI errors, print the camera's USB
    facts, and print what uvc.class and Poseidon logged, so a failed capture shows its reason in the Shell.
*/

#ifndef VHIKIT_H
#define VHIKIT_H

#include <exec/types.h>
#include <exec/lists.h>
#include <dos/dos.h>
#include <libraries/poseidon.h>
#include <resources/log.h>
#include <devices/uvc_capture.h>
#include <vhi/vhi.h>
#include <proto/exec.h>
#include <proto/log.h>
#include <proto/poseidon.h>
#include <stdio.h>
#include <string.h>

#define VHIKIT_MAX_CAMERAS 8

/* Name of the first camera driver that opens: uvc0.vhi .. uvc7.vhi (one per camera bound by uvc.class), then the
 * older single uvc.library. With want set, only that driver is tried. NULL if none opens. */
static const char *vhikit_find_driver(const char *want, char *buf, ULONG size)
{
    struct Library *lib;
    int i;

    if (want) {
        if ((lib = OpenLibrary((CONST_STRPTR)want, 0))) {
            CloseLibrary(lib);
            return want;
        }
        printf("Cannot open the camera driver \"%s\".\n", want);
    } else {
        for (i = 0; i < VHIKIT_MAX_CAMERAS; i++) {
            snprintf(buf, size, "uvc%d.vhi", i);
            if ((lib = OpenLibrary((CONST_STRPTR)buf, 0))) {
                CloseLibrary(lib);
                printf("Camera driver: %s\n", buf);
                return buf;
            }
        }
        snprintf(buf, size, "uvc.library");
        if ((lib = OpenLibrary((CONST_STRPTR)buf, 0))) {
            CloseLibrary(lib);
            printf("Camera driver: %s (older single driver)\n", buf);
            return buf;
        }
        printf("No camera driver found (tried uvc0.vhi to uvc%d.vhi and uvc.library).\n", VHIKIT_MAX_CAMERAS - 1);
    }
    printf("uvc.class creates uvcN.vhi when it binds a USB camera. Check in Trident that the camera is listed and\n"
           "bound to uvc.class, then unplug and replug it.\n");
    return NULL;
}

static const char *vhikit_error(ULONG err)
{
    switch (err) {
    case 0:                        return "no error";
    case VHI_ERR_UNKNOWN_METHOD:   return "the driver does not support this call";
    case VHI_ERR_COULD_NOT_INIT:   return "the camera could not be started";
    case VHI_ERR_NO_HARDWARE:      return "the camera is gone (unplugged or unbound)";
    case VHI_ERR_NO_INPUT_DATA:    return "no complete picture arrived from the camera";
    case VHI_ERR_ERR_WHILE_DIG:    return "error while capturing";
    case VHI_ERR_OUT_OF_MEMORY:    return "out of memory";
    case VHI_ERR_INTERNAL_ERROR:   return "internal driver error";
    case VHI_ERR_UNKNOWN_OPTION:   return "the driver refused this setting or size";
    case VHI_ERR_IO_WRITE:         return "error while sending to the camera";
    case VHI_ERR_IO_READ:          return "error while reading from the camera";
    default:                       return "unknown VHI error";
    }
}

static void vhikit_print_device(const struct UVCDeviceInfo *d)
{
    const char *speed = d->speed == UVC_SPEED_SUPER ? "SuperSpeed (USB 3)" :
                        d->speed == UVC_SPEED_HIGH ? "High speed (USB 2)" :
                        d->speed == UVC_SPEED_LOW ? "Low speed" : "Full speed (USB 1)";

    printf("USB %04lx:%04lx, %s, %s transfers, control interface %lu, streaming interface %lu, %lu modes\n",
           (unsigned long)d->vendor_id, (unsigned long)d->product_id, speed, d->bulk ? "bulk" : "isochronous",
           (unsigned long)d->control_interface, (unsigned long)d->streaming_interface,
           (unsigned long)d->mode_count);
    if (d->negotiated)
        printf("Last stream setup: %lux%lu format %lu frame %lu, interval %lu x 100 ns, alternate %lu, "
               "%lu bytes per packet, %lu bytes per frame\n",
               (unsigned long)d->width, (unsigned long)d->height, (unsigned long)d->format_index,
               (unsigned long)d->frame_index, (unsigned long)d->interval, (unsigned long)d->alternate,
               (unsigned long)d->payload_bytes, (unsigned long)d->frame_bytes);
    else
        printf("No stream has been set up with the camera yet.\n");
}

#define VHIKIT_LOG_LINES 24

static const char *vhikit_level(ULONG flags)
{
    switch (flags & LOGM_Flag_TypeMask) {
    case LOGF_Flag_Type_Error: return "ERROR";
    case LOGF_Flag_Type_Crit:  return "CRIT ";
    case LOGF_Flag_Type_Warn:  return "WARN ";
    case LOGF_Flag_Type_Debug: return "debug";
    default:                   return "info ";
    }
}

/* Print the last uvc.class records from log.resource and the last Poseidon (USB stack) messages. Strings are copied
 * under each lock and printed after it is released. Poseidon's list is only read, never flushed. */
static void vhikit_show_logs(const char *why)
{
    static char lines[VHIKIT_LOG_LINES][400];
    struct Library *LogResBase = (struct Library *)OpenResource("log.resource");
    struct Library *ps;
    ULONG count = 0, i, first;
    APTR entry = NULL;

    printf("\n---- %s: uvc.class log (log.resource), newest last ----\n", why);
    if (!LogResBase)
        printf("log.resource is not available.\n");
    else {
        logLockEntries(LLF_READ);
        while ((entry = logNextEntry(&entry)) && entry != (APTR)-1) {
            STRPTR component = NULL, message = NULL;
            ULONG flags = 0;
            struct TagItem attrs[] = {
                { LOGMA_Flags, (IPTR)&flags },
                { LOGMA_Component, (IPTR)&component },
                { LOGMA_Entry, (IPTR)&message },
                { TAG_DONE, 0 }
            };
            logGetEntryAttrs(entry, attrs);
            if (component && message && strstr((char *)component, "uvc")) {
                snprintf(lines[count % VHIKIT_LOG_LINES], sizeof(lines[0]), "%s %s", vhikit_level(flags),
                         (char *)message);
                count++;
            }
        }
        logUnlockEntries(LLF_READ);
        if (!count)
            printf("No uvc.class records. If the camera is plugged in, uvc.class has not bound it.\n");
        first = count > VHIKIT_LOG_LINES ? count - VHIKIT_LOG_LINES : 0;
        for (i = first; i < count; i++)
            printf("%s\n", lines[i % VHIKIT_LOG_LINES]);
    }

    printf("---- USB stack warnings and errors (Poseidon), newest last ----\n");
    if (!(ps = OpenLibrary("poseidon.library", 4)))
        printf("poseidon.library is not available.\n");
    else {
        struct List *msgs = NULL;
        struct Node *node;

        count = 0;
        psdLockReadPBase();
        psdGetAttrs(PGA_STACK, NULL, PA_ErrorMsgList, &msgs, TAG_END);
        for (node = msgs ? msgs->lh_Head : NULL; node && node->ln_Succ; node = node->ln_Succ) {
            IPTR level = 0, origin = 0, text = 0;
            psdGetAttrs(PGA_ERRORMSG, node, EMA_Level, &level, EMA_Origin, &origin, EMA_Msg, &text, TAG_END);
            if (level < RETURN_WARN)
                continue;
            snprintf(lines[count % VHIKIT_LOG_LINES], sizeof(lines[0]), "%2lu %s: %s", (unsigned long)level,
                     origin ? (char *)origin : "?", text ? (char *)text : "");
            count++;
        }
        psdUnlockPBase();
        CloseLibrary(ps);
        if (!count)
            printf("None.\n");
        first = count > VHIKIT_LOG_LINES ? count - VHIKIT_LOG_LINES : 0;
        for (i = first; i < count; i++)
            printf("%s\n", lines[i % VHIKIT_LOG_LINES]);
    }
    printf("---- end of logs: please send everything above ----\n\n");
}

#endif /* VHIKIT_H */
