#include "../include/OmniRename.h"
#include "OmniRenameImpl.h"

namespace OmniRename {

OmniRenameEngine::OmniRenameEngine() 
    : pImpl(new Impl()) {
}

OmniRenameEngine::~OmniRenameEngine() {
    delete pImpl;
}

void OmniRenameEngine::set_target_directory(const fs::path& directory) {
    pImpl->set_target_directory(directory);
}

void OmniRenameEngine::set_file_filter(const FileFilter& filter) {
    pImpl->set_file_filter(filter);
}

void OmniRenameEngine::add_string_edit_operation(const StringEditOperation& operation) {
    pImpl->add_string_edit_operation(operation);
}

void OmniRenameEngine::set_regex_replace_operation(const RegexReplaceOperation& operation) {
    pImpl->set_regex_replace_operation(operation);
}

void OmniRenameEngine::set_serialize_params(const SerializeParams& params) {
    pImpl->set_serialize_params(params);
}

void OmniRenameEngine::set_randomize_params(const RandomizeParams& params) {
    pImpl->set_randomize_params(params);
}

void OmniRenameEngine::set_timestamp_params(const TimestampParams& params) {
    pImpl->set_timestamp_params(params);
}

void OmniRenameEngine::set_operation_options(const OperationOptions& options) {
    pImpl->set_operation_options(options);
}

std::vector<RenameResult> OmniRenameEngine::execute() {
    return pImpl->execute();
}

bool OmniRenameEngine::undo(const std::string& backup_file) {
    return pImpl->undo(backup_file);
}

std::vector<fs::path> OmniRenameEngine::scan_files() const {
    return pImpl->scan_files();
}

} // namespace OmniRename