#include "Geode/binding/GJLevelList.hpp"
#include "Shared.hpp"
#include <GMD.hpp>
#include <Geode/utils/file.hpp>
#include <Geode/utils/string.hpp>

using namespace geode::prelude;
using namespace gmd;

struct ImportGmdList::Impl {
    std::filesystem::path path;
    GmdListFileType type = DEFAULT_GMD_LIST_TYPE;
    Impl(std::filesystem::path const& path) : path(path) {}
};

ImportGmdList::ImportGmdList(std::filesystem::path const& path)
  : m_impl(std::make_unique<Impl>(path)) {}

ImportGmdList ImportGmdList::from(std::filesystem::path const& path) {
    return ImportGmdList(path);
}
ImportGmdList::~ImportGmdList() {}

Result<Ref<GJLevelList>> ImportGmdList::intoList() {
    auto pathStr = geode::utils::string::pathToString(m_impl->path);
    GEODE_UNWRAP_INTO(auto data, file::readString(pathStr)
        .mapErr([pathStr](std::string err) { return fmt::format("Unable to read {}: {}", pathStr, err); })
    );
    handlePlistDataForParsing(data);

    auto dict = std::make_unique<DS_Dictionary>();
    if (!dict.get()->loadRootSubDictFromString(data)) {
        return Err("Unable to parse list data");
    }
    dict->stepIntoSubDictWithKey("root");

    auto list = GJLevelList::create();
    list->dataLoaded(dict.get());
    list->m_listType = GJLevelType::Editor;
    list->m_isEditable = true;

    return Ok(list);
}

struct ExportGmdList::Impl {
    GmdListFileType type = DEFAULT_GMD_LIST_TYPE;
    Ref<GJLevelList> list;
    Impl(GJLevelList* list) : list(list) {}
};

ExportGmdList::ExportGmdList(GJLevelList* list)
  : m_impl(std::make_unique<Impl>(list)) {}

ExportGmdList ExportGmdList::from(GJLevelList* list) {
    return ExportGmdList(list);
}
ExportGmdList::~ExportGmdList() {}

geode::Result<geode::ByteVector> ExportGmdList::intoBytes() const {
    auto dict = std::make_unique<DS_Dictionary>();
    m_impl->list->encodeWithCoder(dict.get());
    auto data = std::string(dict->saveRootSubDictToString());
    return Ok(ByteVector(data.begin(), data.end()));
}

geode::Result<> ExportGmdList::intoFile(std::filesystem::path const& path) const {
    GEODE_UNWRAP_INTO(auto data, this->intoBytes());
    GEODE_UNWRAP(file::writeBinary(geode::utils::string::pathToString(path), data));
    return Ok();
}
ImportGmdList& ImportGmdList::setType(GmdListFileType type) {
    m_impl->type = type;
    return *this;
}

ExportGmdList& ExportGmdList::setType(GmdListFileType type) {
    m_impl->type = type;
    return *this;
}
    
Result<> gmd::exportListAsGmd(GJLevelList* list, std::filesystem::path const& to, GmdListFileType type) {
    return ExportGmdList::from(list).setType(type).intoFile(to);
}

Result<Ref<GJLevelList>> gmd::importGmdAsList(std::filesystem::path const& from) {
    return ImportGmdList::from(from).setType(DEFAULT_GMD_LIST_TYPE).intoList();
}
