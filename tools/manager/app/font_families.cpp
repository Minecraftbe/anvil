// Resolve installed text faces through DirectWrite, including per-user fonts
// and individual faces within a TrueType collection. Never load a path from TOML.
#include "platform.hpp"

#include <dwrite.h>
#include <wrl/client.h>

#include <algorithm>

namespace anvil::manager {
namespace {
using Microsoft::WRL::ComPtr;

std::string family_name(IDWriteFontFamily& family, const wchar_t* locale) {
    ComPtr<IDWriteLocalizedStrings> names;
    if (FAILED(family.GetFamilyNames(&names)) || !names->GetCount()) return {};
    UINT32 index = 0, length = 0;
    BOOL found = FALSE;
    if (FAILED(names->FindLocaleName(locale, &index, &found)) || !found) index = 0;
    if (FAILED(names->GetStringLength(index, &length)) || !length || length > 256) return {};
    std::wstring name(length + 1, L'\0');
    if (FAILED(names->GetString(index, name.data(), length + 1))) return {};
    name.resize(length);
    const auto utf8 = std::filesystem::path(name).u8string();
    return std::string(utf8.begin(), utf8.end());
}

FontFile resolve_face(IDWriteFontFamily& family, DWRITE_FONT_WEIGHT weight) {
    ComPtr<IDWriteFont> font;
    if (FAILED(family.GetFirstMatchingFont(weight, DWRITE_FONT_STRETCH_NORMAL, DWRITE_FONT_STYLE_NORMAL, &font)) ||
        font->IsSymbolFont()) return {};
    for (const wchar_t ch : L"Aa09") {
        if (!ch) break;
        BOOL has = FALSE;
        if (FAILED(font->HasCharacter(ch, &has)) || !has) return {};
    }
    ComPtr<IDWriteFontFace> face;
    if (FAILED(font->CreateFontFace(&face))) return {};
    const auto type = face->GetType();
    if (type != DWRITE_FONT_FACE_TYPE_TRUETYPE && type != DWRITE_FONT_FACE_TYPE_CFF &&
        type != DWRITE_FONT_FACE_TYPE_OPENTYPE_COLLECTION) return {};
    UINT32 count = 0;
    ComPtr<IDWriteFontFile> file;
    if (FAILED(face->GetFiles(&count, nullptr)) || count != 1 || FAILED(face->GetFiles(&count, file.GetAddressOf()))) return {};
    ComPtr<IDWriteFontFileLoader> loader;
    ComPtr<IDWriteLocalFontFileLoader> local;
    const void* key = nullptr;
    UINT32 bytes = 0, length = 0;
    if (FAILED(file->GetLoader(&loader)) || FAILED(loader.As(&local)) ||
        FAILED(file->GetReferenceKey(&key, &bytes)) || FAILED(local->GetFilePathLengthFromKey(key, bytes, &length))) return {};
    std::wstring path(length + 1, L'\0');
    if (FAILED(local->GetFilePathFromKey(key, bytes, path.data(), length + 1))) return {};
    path.resize(length);
    return {path, face->GetIndex()};
}

std::vector<ManagerFont> enumerate_fonts() {
    ComPtr<IDWriteFactory> factory;
    ComPtr<IDWriteFontCollection> collection;
    if (FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                   reinterpret_cast<IUnknown**>(factory.GetAddressOf()))) ||
        FAILED(factory->GetSystemFontCollection(&collection))) return {};
    std::vector<ManagerFont> result;
    wchar_t locale[LOCALE_NAME_MAX_LENGTH]{};
    const bool localized = GetUserDefaultLocaleName(locale, LOCALE_NAME_MAX_LENGTH) > 0;
    for (UINT32 i = 0; i < collection->GetFontFamilyCount(); ++i) {
        ComPtr<IDWriteFontFamily> family;
        if (FAILED(collection->GetFontFamily(i, &family))) continue;
        const auto name = family_name(*family.Get(), L"en-us");
        if (name.empty() || name == default_ui_font.name || name.front() == '@') continue;
        const auto regular = resolve_face(*family.Get(), DWRITE_FONT_WEIGHT_NORMAL);
        if (regular.path.empty()) continue;
        auto semibold = resolve_face(*family.Get(), DWRITE_FONT_WEIGHT_SEMI_BOLD);
        if (semibold.path.empty()) semibold = regular;
        auto bold = resolve_face(*family.Get(), DWRITE_FONT_WEIGHT_BOLD);
        if (bold.path.empty()) bold = semibold;
        const auto local = localized ? family_name(*family.Get(), locale) : std::string();
        result.push_back({name, regular, semibold, bold, local == name ? std::string() : local});
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    return result;
}
}  // namespace

const std::vector<ManagerFont>& installed_fonts() {
    // Pointers in ManagerSettings remain valid for the lifetime of the app.
    static const auto fonts = enumerate_fonts();
    return fonts;
}
}  // namespace anvil::manager
