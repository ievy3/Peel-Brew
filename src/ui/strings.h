// SPDX-License-Identifier: MIT
// Every word of the interface, in four languages side by side.
#pragma once
#include <string>
#include "../database/catalog.h"
#include "../download/download.h"

struct Text {
    const char* in[LANGUAGES];      // en, ko, zh-cn, zh-hant
};

namespace words {
extern const Text discover, library, settings, search, all, noResults, noResultsHint, emptyLibrary, emptyLibraryHint,
    back, exit, select, filter, close, cancel, retry, get, installed, update, changed, yours, download, remove, confirmRemove,
    removeNote, removed, removeFailed, removeRefused, openPeel, openPeelNote, chooseCard, cardFull, noCard, noCardHint,
    card, free, of, downloading, verifying, attempt, done, doneHint, failed, version, developer, released, size, license, players,
    controls, compat, tested, notTested, knownIssues, category, theme, dark, light, sort, byName, byDate, language, system, defaultCard, ask,
    imageCache, clearCache, cleared, database, games, find, app, credits, storage, notInserted, sourcePage, menu, erase, space, show, type,
    offline, yoursNote, changedNote, unlistedNote, updateNote, file, ports, needOriginal, needNote, needFiles, needFolder, needShow, needThen, saveFailed, catalogBroken, homebrewNote,
    checkNow, checkOnOpen, checking, listNote, listCurrent, listUpdated, listFailed, listFailedNote, newApp, newAppNote;
extern const Text grade[4];         // in the order of Grade
constexpr int CATEGORIES = 11;
extern const Text category_[CATEGORIES];
extern const char* const categoryIds[CATEGORIES];
}
const Text& failureText(Failure f);
const Text& categoryText(const std::string& id);
extern const char* const CREDITS[];     // English, as the sources ask; ends with nullptr
