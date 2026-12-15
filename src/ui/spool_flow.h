#pragma once

#include <lvgl.h>

#include "services/spool_color.h"

// spoolHasAnyTag(JsonObjectConst), the link flow's rule for what counts as
// bound, is public as well but declared where it is used, in
// spoolman_lookup.cpp: this header is included after lang.h in places, and
// ArduinoJson's templates do not survive the T() macro in front of them.

void fetchUnlinkedSpools();
// The link list: DONE when it came out of the cache and is built, PENDING
// while the backend worker fetches it (the loop carries on, see
// linkFetchTick() in spool_flow.cpp), FAILED when there is none to show - the
// popup explains, the picker stays shut.
enum LinkFetch : uint8_t { LINK_FETCH_FAILED, LINK_FETCH_DONE, LINK_FETCH_PENDING };
// `cache_only`: a list the spool cache cannot prove is not fetched - FAILED,
// without the waiting card and without a word about the server.
LinkFetch fetchAllSpoolsForLink(bool is_bambu, const char* material_filter, bool archived_only = false,
                                bool cache_only = false);

// One spool the link list would put at its top for the Bambu tag on the pad.
struct LinkCandidate {
  int   id;
  char  name[64];                          // material and name, as the list row
  char  color_hex[SPOOL_COLOR_HEX_MAX];
  float weight_g;                          // what the list row shows
  bool  unused;                            // never weighed: weight_g is the total, "new"
  bool  weight_hit;                        // and whether it matches the scale
};
// The spools of the link list that agree with the Bambu tag on the pad, best
// first, in the list's own order: the same filter, the same ranks, and the
// same tag comparison as the link confirmation. Out of the spool cache only,
// so it costs one stamp request and never a download. Fills up to `max`,
// returns how many there are in all, -1 when the cache could not serve.
// Loop task only.
int linkSuggestCandidates(LinkCandidate* out, int max);
// The spool a tag this scale wrote names (services/tag_create_ntag.h), when
// the link list holds it unbound and it is still the filament the tag says:
// 1 with `out` filled, 0 when it is gone, bound or another filament (another
// server's spool of the same number), -1 when the cache could not serve.
// The UID it would be linked by is link_tag_uid. Loop task only.
struct TagOwnSpool;
int linkSuggestOwnSpool(const TagOwnSpool& tag, LinkCandidate* out);
// The link list for the tag on the pad, as "Link" opens it: the Bambu list,
// or for an NTAG every unbound spool. With a spool id from one of the two
// above the list opens with that spool's confirmation over it, as if its row
// had been tapped; 0 opens the list alone. Loop task only.
void linkSuggestOpenList(int pick_spool_id, bool is_bambu = true);
void closeLinkList();
void showLinkList();
void showLinkEntryPopup(bool is_bambu);
void closeLinkEntryPopup();
void showIdInputPopup(bool is_bambu, bool is_copy = false);
void closeIdInputPopup();
void linkIdLookupAndPatch(int entered_id, bool is_bambu);
// add_mode turns the popup from "already tagged, overwrite?" into "already has
// UIDs, add one?". In that mode existing_tag carries the card_uids list, which
// is shown as a count rather than verbatim.
void showWarnPopupA(int spool_id, const char* existing_tag, bool is_bambu,
                    const char* link_uuid, bool add_mode = false);
void showWarnPopupB(int spool_id, bool is_bambu);
void doLinkPatch(int spool_id, bool is_bambu);

// Binds a further tag to the spool the last link went to - the chip on the
// other flange, answered into the second tag popup.
//
// Runs the very same doLinkPatch() as the first tag, which is the whole point:
// the write, the conflict message, the reload and the tag write question all
// come along instead of being reimplemented beside them. Only two things are
// different, and both are held in this module because that is where they
// belong: the write is marked as an addition, so FilaMan aims at its second
// column instead of overwriting the first, and the second tag question itself
// is suppressed - otherwise answering it would ask it again, forever.
//
// `uid` is what the reader reported. A chip whose tray uuid has been read is a
// Bambu chip by g_tag, as for the first tag. `bambu_chip` says the same for a
// chip that opened with the Bambu keys before its tray uuid came in: it is
// linked by its UID as a Bambu chip, the tray uuid being on the spool already.
void linkAdditionalTag(int spool_id, const char* uid, bool bambu_chip);

// A link made somewhere else resolved the tag on the reader - Spoolman's own
// web page, say. spoolmanRecheckTick() calls this on the hit; once the loop's
// re-read has found the spool, the follow-ups a link from the scale gets (the
// tag write, the second tag) are armed.
void spoolFlowExpectRemoteLink();
// The second tag question alone, for a link the scale's own web page made
// together with a write - the tag is already written, so only that follows.
void spoolFlowAskSecondTag(int spool_id);
// The "move the tag off spool N?" question, for uiModalWaiting().
bool isSpoolFlowTagMoveOpen();
// The "archive the spool the tag left behind?" question, for uiModalWaiting().
bool isSpoolFlowArchiveLeftOpen();
void showVendorList();
void showMaterialList(const char* vendor_name);
void showMaterialSubList(const char* vendor_name, const char* material_prefix);
void showFilteredSpoolList(const char* vendor_name, const char* material_prefix, const char* material_full);

void showCopyEntryPopup();
void closeCopyEntryPopup();
void showCopySpoolList();
struct CopyLook;   // spool_flow_internal.h
void showCopyConfirmPopup(int template_spool_id, int template_filament_id, const char* template_name,
                          float template_remaining, float template_initial, float template_spool_w,
                          const CopyLook* look = nullptr);
void doCopySpoolCreate(int template_spool_id, int template_filament_id,
                       float template_initial, float template_spool_w, float price);

void hideSpoolFlowOverlays();
void deleteSpoolFlowOverlays();
void handleSpoolFlowDeferredActions();
void setSpoolFlowIdInputOpen(bool open);
bool isSpoolFlowIdInputOpen();
bool isSpoolFlowLinkEntryOpen();

extern char link_tag_uid[24];
extern bool link_popup_dismissed;
extern unsigned long link_tag_first_seen_ms;
extern lv_obj_t *btn_copy;
