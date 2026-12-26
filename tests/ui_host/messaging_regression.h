// SPDX-License-Identifier: MIT
// Same shared state-machine regressions run through both actual UI fixtures.
namespace ui_message_regression {
unsigned count=0;ui::Action last{};
int lastField=0;char lastText[65]{};
void emit(ui::Action action,int field,const char* text){++count;last=action;lastField=field;std::snprintf(lastText,sizeof(lastText),"%s",text);}
template<class Check> void run(Check check) {
  using namespace ui::messages;
  ui::Model m;State s;count=0;
  open(s,m);choose(s,0,m,emit);
  check(count==1&&last==ui::Action::StartMessages&&s.screen==Screen::Mode,"queued start does not falsely show active message menu");
  m.messages_transitioning=true;refreshRecord(s,m);
  check(s.screen==Screen::Mode&&s.error[0],"asynchronous BLE preparation remains visible in protocol chooser");
  choose(s,1,m,emit);check(count==1&&s.screen==Screen::Mode,"protocol selection during radio transition emits no competing start");
  m.messages.active=true;m.messages.protocol=Protocol::Meshtastic;refreshRecord(s,m);
  check(s.screen==Screen::Mode,"active-looking stale model cannot bypass unfinished transition");
  m.messages_transitioning=false;m.messages.protocol=Protocol::MeshCore;refreshRecord(s,m);
  check(s.screen==Screen::Mode,"different active protocol does not satisfy pending start");
  m.messages.protocol=Protocol::Meshtastic;refreshRecord(s,m);
  check(s.screen==Screen::Chat&&s.pending_protocol==Protocol::Unknown,"matching active owner alone completes start UI");
  feedAction(s,2,m);choose(s,7,m,emit);check(last==ui::Action::StopMessages&&s.screen==Screen::Mode,"protocol change first requests stop");
  m.messages.active=false;m.messages_transitioning=true;const auto stopped=count;
  choose(s,1,m,emit);check(count==stopped&&s.screen==Screen::Mode,"BLE restore blocks new protocol start");
  m.messages_transitioning=false;choose(s,1,m,emit);
  check(count==stopped+1&&s.screen==Screen::Mode,"restored radio accepts explicit next protocol request without assuming success");
  std::strcpy(m.notice,"Radio initialization failed");refreshRecord(s,m);
  check(s.screen==Screen::Mode&&!s.error[0],"failed start retains chooser and leaves owning notice visible");
  check(back(s,emit)==Result::Exit&&s.pending_protocol==Protocol::Unknown&&last==ui::Action::StopMessages,"Back cancels pending start rather than leaving latent UI activation");

  tunnel::messaging::Contact contacts[2]{};
  contacts[0].protocol=contacts[1].protocol=Protocol::Meshtastic;
  contacts[0].node=0x12345678;contacts[1].node=0xabcdef12;
  contacts[0].public_key[0]=1;contacts[1].public_key[0]=2;contacts[0].trusted=contacts[1].trusted=true;
  m.messages.contacts=contacts;m.messages.contact_count=2;m.messages.active=m.messages.tx_enabled=true;m.messages.protocol=Protocol::Meshtastic;
  s=State{};s.screen=Screen::Contacts;choose(s,0,m,emit);
  check(choose(s,0,m,emit)==Result::Edit,"trusted contact starts a snapshot-bound draft");
  const State selected=s;const auto original=contacts[0];const auto before=count;
  contacts[0]=contacts[1];check(!submit(s,"private draft",m,emit)&&count==before,"compacted contact index cannot redirect an existing private draft");
  contacts[0]=original;contacts[0].public_key[0]^=1;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"changed fingerprint blocks stale private draft");
  contacts[0]=original;contacts[0].node^=1;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"changed node with same public key blocks stale private draft");
  contacts[0]=original;contacts[0].trusted=false;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"revoked trust blocks private draft");
  contacts[0]=original;contacts[0].key_changed=true;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"key-change warning blocks private draft");
  contacts[0]=original;m.messages.protocol=Protocol::MeshCore;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"protocol switch cannot redirect private draft");
  m.messages.protocol=Protocol::Meshtastic;m.messages.contact_count=0;s=selected;check(!submit(s,"private draft",m,emit)&&count==before,"deleted contact blocks private draft");
  m.messages.contact_count=255;s=selected;s.target=8;check(!submit(s,"private draft",m,emit)&&count==before,"malformed count cannot extend contact backing array");
  m.messages.contact_count=2;s=selected;check(submit(s,"private draft",m,emit)&&count==before+1&&last==ui::Action::SendMessage,"unchanged trusted snapshot may submit one private message");
  s.screen=Screen::Menu;choose(s,1,m,emit);const auto channelBefore=count;m.messages.protocol=Protocol::MeshCore;
  check(!submit(s,"channel draft",m,emit)&&count==channelBefore,"channel draft cannot silently move to another protocol");

  m.messages.protocol=Protocol::Meshtastic;m.messages.contact_count=2;contacts[0]=original;contacts[0].trusted=false;
  const auto review=[&](){s=State{};s.screen=Screen::Contacts;choose(s,0,m,emit);choose(s,1,m,emit);};
  review();char reviewedKey[65];fingerprint(s.contact,reviewedKey);const auto trustBefore=count;
  choose(s,1,m,emit);
  check(count==trustBefore+1&&last==ui::Action::TrustContact&&lastField==0&&!std::strcmp(lastText,reviewedKey),"trust request binds the complete displayed key and selected slot");
  check(s.screen==Screen::Contact&&!s.contact.trusted,"queued trust does not optimistically claim save success");
  contacts[0].trusted=true;
  check(choose(s,0,m,emit)==Result::Edit&&s.contact.trusted,"successful trust permits immediate private compose without requiring another redraw");
  contacts[0].trusted=false;review();choose(s,1,m,emit);const auto failedSave=count;refreshRecord(s,m);
  check(!s.contact.trusted&&choose(s,0,m,emit)==Result::None&&count==failedSave,"failed trust save leaves private compose unavailable");
  contacts[0]=original;review();contacts[0].trusted=false;refreshRecord(s,m);
  check(!s.contact.trusted&&!s.contact_stale,"same-identity trust revocation is reflected without replacing the snapshot");
  contacts[0]=original;review();contacts[0].key_changed=true;refreshRecord(s,m);s.screen=Screen::Contact;
  check(s.contact.key_changed&&choose(s,0,m,emit)==Result::None,"same-identity key warning still blocks private compose");
  contacts[0]=original;review();const State keyReview=s;contacts[0].public_key[1]^=1;refreshRecord(s,m);
  check(s.contact_stale&&!std::memcmp(s.contact.public_key,keyReview.contact.public_key,32),"redraw preserves reviewed fingerprint when live key changes");
  const auto changedBefore=count;choose(s,1,m,emit);
  check(count==changedBefore&&s.error[0],"changed key cannot be trusted from its stale review screen");
  s=keyReview;choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"trust press rechecks changed key even before the next redraw");
  contacts[0]=original;review();contacts[0].node^=1;choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"trust press rejects changed node even with matching key");
  contacts[0]=original;review();contacts[0].protocol=Protocol::MeshCore;choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"trust press rejects changed protocol even with matching key");
  contacts[0]=original;review();contacts[0]=contacts[1];refreshRecord(s,m);choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"compacted or moved contact slot cannot receive an old approval");
  contacts[0]=original;review();m.messages.contact_count=0;refreshRecord(s,m);choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"forgotten contact cannot be trusted from a stale view");
  m.messages.contact_count=2;refreshRecord(s,m);choose(s,1,m,emit);
  check(count==changedBefore&&s.contact_stale,"a stale review requires reopening even if the same contact returns");
  review();choose(s,1,m,emit);
  check(count==changedBefore+1&&!s.contact_stale&&!std::strcmp(lastText,reviewedKey),"reopening the contact permits fresh fingerprint-bound approval");
  for(const auto protocol:{Protocol::Meshtastic,Protocol::MeshCore}) {
    m=ui::Model{};s=State{};open(s,m);
    if(protocol==Protocol::Meshtastic) {
      choose(s,2,m,emit);check(lastField==1&&!std::strcmp(lastText,"LONG_FAST"),"LongFast selects the public shortcut");
      choose(s,3,m,emit);check(lastField==1&&!std::strcmp(lastText,"LONG_TURBO"),"LongTurbo selects a distinct public shortcut");
    } else choose(s,1,m,emit);
    m.messages.protocol=protocol;m.messages.active=true;m.messages.tx_enabled=true;refreshRecord(s,m);
    check(s.screen==Screen::Chat,"choosing a network opens its channel feed");
    contacts[0]=original;contacts[0].protocol=protocol;contacts[0].node=protocol==Protocol::MeshCore?0:1;
    m.messages.contacts=contacts;m.messages.contact_count=1;
    Record history[4]{};
    for(unsigned i=0;i<4;++i) {
      auto& r=history[i];r.protocol=protocol;r.direct=i!=2;r.outgoing=i==1;r.id=4-i;
      r.peer=contacts[0].node;std::memcpy(r.peer_key,contacts[0].public_key,32);
      std::snprintf(r.name,sizeof(r.name),"same name");
    }
    history[3].peer_key[0]^=1;m.messages.history=history;m.messages.history_count=4;
    check(ui::messages::count(s,m)==1 && dmCount(m)==2,"channel excludes private texts and identical peer names stay separate");
    choose(s,0,m,emit);check(!s.record.direct && reply(s,m)==Result::Edit && s.target==-1,"public reply stays on the channel");
    back(s,emit);feedAction(s,1,m);choose(s,0,m,emit);
    check(s.screen==Screen::Thread && ui::messages::count(s,m)==2,"private conversation groups incoming and outgoing for one identity");
    m.messages.tx_enabled=false;const auto beforeWrite=count;
    check(feedAction(s,0,m)==Result::None && s.screen==Screen::TxConfirm && count==beforeWrite,"Reply prompts for TX only when needed");
    choose(s,0,m,emit);check(s.screen==Screen::Thread&&count==beforeWrite,"cancel returns to same DM without sending");
    feedAction(s,0,m);check(choose(s,1,m,emit)==Result::Edit && count==beforeWrite+1 && last==ui::Action::ToggleMessageTx,"explicit consent opens same private draft");
    m.messages.tx_enabled=true;check(submit(s,"reply",m,emit)&&last==ui::Action::SendMessage&&lastField==0&&s.screen==Screen::Thread,"reply stays in the private thread");
    contacts[0].public_key[0]^=1;const auto sentBefore=count;
    check(feedAction(s,0,m)==Result::None && s.error[0] && count==sentBefore,"replaced key cannot redirect a reply to a different identity");
  }
}
}
