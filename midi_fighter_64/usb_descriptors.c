// USB Descriptors for Midifighter 64 (2026 firmware reconstruction)
// Differences vs 2017 source:
//   1. DeviceDescriptor.SerialNumStrIndex: NO_DESCRIPTOR (0x00) -> USE_INTERNAL_SERIAL (0xDC)
//      so LUFA serves the unique ATmega32U4 signature-row serial number automatically.
//   2. ManufacturerString: L"www.djtechtools.com®" -> L"DJ TechTools".
//      Note: The 2026 binary retains .Size = USB_STRING_LEN(19) (40 B) from the 2017 string
//      even though "DJ TechTools" is 12 chars (26 B). Set MATCH_2026_MFR_LEN_QUIRK to 1
//      to reproduce that exact byte, or 0 (default) for USB-spec-compliant 26 B length.

#include "usb_descriptors.h"
#include "constants.h"

#ifndef MATCH_2026_MFR_LEN_QUIRK
#define MATCH_2026_MFR_LEN_QUIRK 0
#endif

const USB_Descriptor_Device_t PROGMEM DeviceDescriptor =
{
    .Header                 = { .Size = sizeof(USB_Descriptor_Device_t),
                                .Type = DTYPE_Device },
    .USBSpecification       = VERSION_BCD(1, 1, 0),
    .Class                  = 0x00,
    .SubClass               = 0x00,
    .Protocol               = 0x00,
    .Endpoint0Size          = FIXED_CONTROL_ENDPOINT_SIZE,
    .VendorID               = 0x2580,  // DJ TechTools VID
    .ProductID              = 0x0008,  // Midi Fighter 64 PID
    .ReleaseNumber          = VERSION_BCD(0, 0, 2),
    .ManufacturerStrIndex   = 0x01,
    .ProductStrIndex        = 0x02,
    .SerialNumStrIndex      = USE_INTERNAL_SERIAL, // 0xDC (changed from NO_DESCRIPTOR in 2026)
    .NumberOfConfigurations = FIXED_NUM_CONFIGURATIONS
};

const USB_Descriptor_Configuration_t PROGMEM ConfigurationDescriptor = {
    .Config = {
        .Header                   = { .Size = sizeof(USB_Descriptor_Configuration_Header_t),
                                      .Type = DTYPE_Configuration },
        .TotalConfigurationSize   = sizeof(USB_Descriptor_Configuration_t),
        .TotalInterfaces          = 2,
        .ConfigurationNumber      = 1,
        .ConfigurationStrIndex    = NO_DESCRIPTOR,
        .ConfigAttributes         = (USB_CONFIG_ATTR_RESERVED),
        .MaxPowerConsumption      = USB_CONFIG_POWER_MA(480)
    },

    .Audio_ControlInterface = {
        .Header                   = { .Size = sizeof(USB_Descriptor_Interface_t),
                                      .Type = DTYPE_Interface },
        .InterfaceNumber          = 0,
        .AlternateSetting         = 0,
        .TotalEndpoints           = 0,
        .Class                    = 0x01,
        .SubClass                 = 0x01,
        .Protocol                 = 0x00,
        .InterfaceStrIndex        = NO_DESCRIPTOR
    },

    .Audio_ControlInterface_SPC = {
        .Header                   = { .Size = sizeof(USB_Audio_Descriptor_Interface_AC_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_Header,
        .ACSpecification          = VERSION_BCD(1, 0, 0),
        .TotalLength              = sizeof(USB_Audio_Descriptor_Interface_AC_t),
        .InCollection             = 1,
        .InterfaceNumber          = 1
    },

    .Audio_StreamInterface = {
        .Header                   = { .Size = sizeof(USB_Descriptor_Interface_t),
                                      .Type = DTYPE_Interface },
        .InterfaceNumber          = 1,
        .AlternateSetting         = 0,
        .TotalEndpoints           = 2,
        .Class                    = 0x01,
        .SubClass                 = 0x03,
        .Protocol                 = 0x00,
        .InterfaceStrIndex        = NO_DESCRIPTOR
    },

    .Audio_StreamInterface_SPC = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_AudioInterface_AS_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_General,
        .AudioSpecification       = VERSION_BCD(1, 0, 0),
        .TotalLength              = (sizeof(USB_Descriptor_Configuration_t) -
                                      offsetof(USB_Descriptor_Configuration_t, Audio_StreamInterface_SPC))
    },

    .MIDI_In_Jack_Emb = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_InputJack_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_InputTerminal,
        .JackType                 = MIDI_JACKTYPE_Embedded,
        .JackID                   = 0x01,
        .JackStrIndex             = NO_DESCRIPTOR
    },

    .MIDI_In_Jack_Ext = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_InputJack_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_InputTerminal,
        .JackType                 = MIDI_JACKTYPE_External,
        .JackID                   = 0x02,
        .JackStrIndex             = NO_DESCRIPTOR
    },

    .MIDI_Out_Jack_Emb = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_OutputJack_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_OutputTerminal,
        .JackType                 = MIDI_JACKTYPE_Embedded,
        .JackID                   = 0x03,
        .NumberOfPins             = 1,
        .SourceJackID             = {0x02},
        .SourcePinID              = {0x01},
        .JackStrIndex             = NO_DESCRIPTOR
    },

    .MIDI_Out_Jack_Ext = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_OutputJack_t),
                                      .Type = DTYPE_CSInterface },
        .Subtype                  = AUDIO_DSUBTYPE_CSInterface_OutputTerminal,
        .JackType                 = MIDI_JACKTYPE_External,
        .JackID                   = 0x04,
        .NumberOfPins             = 1,
        .SourceJackID             = {0x01},
        .SourcePinID              = {0x01},
        .JackStrIndex             = NO_DESCRIPTOR
    },

    .MIDI_In_Jack_Endpoint = {
        .Endpoint = {
            .Header              = { .Size = sizeof(USB_Audio_Descriptor_StreamEndpoint_Std_t),
                                     .Type = DTYPE_Endpoint },
            .EndpointAddress     = (ENDPOINT_DIR_OUT | MIDI_STREAM_OUT_EPNUM),
            .Attributes          = (EP_TYPE_BULK | ENDPOINT_ATTR_NO_SYNC | ENDPOINT_USAGE_DATA),
            .EndpointSize        = MIDI_STREAM_EPSIZE,
            .PollingIntervalMS   = 0
        },
        .Refresh                  = 0,
        .SyncEndpointNumber       = 0
    },

    .MIDI_In_Jack_Endpoint_SPC = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_Jack_Endpoint_t),
                                      .Type = DTYPE_CSEndpoint },
        .Subtype                  = AUDIO_DSUBTYPE_CSEndpoint_General,
        .TotalEmbeddedJacks       = 0x01,
        .AssociatedJackID         = {0x01}
    },

    .MIDI_Out_Jack_Endpoint = {
        .Endpoint = {
            .Header              = { .Size = sizeof(USB_Audio_Descriptor_StreamEndpoint_Std_t),
                                     .Type = DTYPE_Endpoint },
            .EndpointAddress     = (ENDPOINT_DIR_IN | MIDI_STREAM_IN_EPNUM),
            .Attributes          = (EP_TYPE_BULK | ENDPOINT_ATTR_NO_SYNC | ENDPOINT_USAGE_DATA),
            .EndpointSize        = MIDI_STREAM_EPSIZE,
            .PollingIntervalMS   = 0
        },
        .Refresh                  = 0,
        .SyncEndpointNumber       = 0
    },

    .MIDI_Out_Jack_Endpoint_SPC = {
        .Header                   = { .Size = sizeof(USB_MIDI_Descriptor_Jack_Endpoint_t),
                                      .Type = DTYPE_CSEndpoint },
        .Subtype                  = AUDIO_DSUBTYPE_CSEndpoint_General,
        .TotalEmbeddedJacks       = 0x01,
        .AssociatedJackID         = {0x03}
    }
};

const USB_Descriptor_String_t PROGMEM LanguageString =
{
    .Header                 = { .Size = USB_STRING_LEN(1),
                                .Type = DTYPE_String },
    .UnicodeString          = {LANGUAGE_ID_ENG}
};

const USB_Descriptor_String_t PROGMEM ManufacturerString =
{
#if MATCH_2026_MFR_LEN_QUIRK
    .Header                 = { .Size = USB_STRING_LEN(19), // 0x28 (original 2026 binary quirk)
                                .Type = DTYPE_String },
#else
    .Header                 = { .Size = USB_STRING_LEN(12), // 0x1A (exact length of "DJ TechTools")
                                .Type = DTYPE_String },
#endif
    .UnicodeString          = L"DJ TechTools"
};

const USB_Descriptor_String_t PROGMEM ProductString =
{
    .Header                 = { .Size = USB_STRING_LEN(15),
                                .Type = DTYPE_String },
    .UnicodeString          = L"Midi Fighter 64"
};

// Retained from 2017 (string index 3; unused by host when iSerial = USE_INTERNAL_SERIAL)
const USB_Descriptor_String_t PROGMEM SerialString =
{
    .Header                 = { .Size = USB_STRING_LEN(8),
                                .Type = DTYPE_String },
    .UnicodeString          = L"6666666A"
};

uint16_t CALLBACK_USB_GetDescriptor(const uint16_t wValue,
                                    const uint8_t wIndex,
                                    const void** const DescriptorAddress)
{
    const uint8_t  DescriptorType   = (wValue >> 8);
    const uint8_t  DescriptorNumber = (wValue & 0xFF);
    const void* Address = NULL;
    uint16_t    Size    = NO_DESCRIPTOR;

    switch (DescriptorType) {
    case DTYPE_Device:
        Address = &DeviceDescriptor;
        Size    = sizeof(USB_Descriptor_Device_t);
        break;
    case DTYPE_Configuration:
        Address = &ConfigurationDescriptor;
        Size    = sizeof(USB_Descriptor_Configuration_t);
        break;
    case DTYPE_String:
        switch (DescriptorNumber) {
        case 0x00:
            Address = &LanguageString;
            Size    = pgm_read_byte(&LanguageString.Header.Size);
            break;
        case 0x01:
            Address = &ManufacturerString;
            Size    = pgm_read_byte(&ManufacturerString.Header.Size);
            break;
        case 0x02:
            Address = &ProductString;
            Size    = pgm_read_byte(&ProductString.Header.Size);
            break;
        case 0x03:
            Address = &SerialString;
            Size    = pgm_read_byte(&SerialString.Header.Size);
            break;
        }
        break;
    }
    *DescriptorAddress = Address;
    return Size;
}
