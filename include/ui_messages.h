#pragma once
#include "ui.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

// Bounded navigation shared by both displays. The model's record pointers are
// borrowed only during an event/draw. A detail view owns one selected snapshot.
namespace ui { namespace messages {
using tunnel::messaging::Contact;
using tunnel::messaging::Record;
using tunnel::mesh::Protocol;
enum class Screen { Mode, Chat, Directs, Thread, Menu, Inbox, Detail, Contacts, Contact, Trust, Settings, TxConfirm, Identity };
enum class Result { None, Edit, Exit };
constexpr const char* settingNames[]={"Display name", "Meshtastic channel", "Meshtastic key (hex)", "MeshCore key (hex)", "Meshtastic hop limit"};
struct State {
  Screen screen=Screen::Mode;
  Screen list=Screen::Inbox, compose_from=Screen::Menu, contact_parent=Screen::Menu;
  bool resume_compose=false;
  unsigned selected=0, setting=0;
  int target=-1;
  bool composing=false;
  bool contact_stale=false;
  Protocol pending_protocol=Protocol::Unknown;
  Protocol compose_protocol=Protocol::Unknown;
  Record record{};
  Contact contact{};
  char error[64]{};
};
inline const char* protocolName(Protocol p) {return p==Protocol::MeshCore?"MeshCore":p==Protocol::Meshtastic?"Meshtastic":"Unknown";}
inline void fingerprint(const Contact& c,char (&out)[65]) {
  for(unsigned i=0;i<32;++i)std::snprintf(out+i*2,3,"%02X",unsigned(c.public_key[i]));
}
inline bool hasKey(const Contact& c) {for(auto b:c.public_key)if(b)return true;return false;}
inline bool canDirect(const Contact& c) {return c.trusted && !c.key_changed && hasKey(c);}
inline bool feed(Screen screen) {
  return screen==Screen::Chat || screen==Screen::Directs || screen==Screen::Thread;
}
inline bool samePeer(const Record& a,const Record& b) {
  return a.protocol==b.protocol && a.peer==b.peer && !std::memcmp(a.peer_key,b.peer_key,32);
}
// Six newest-first records. DMs show one row per identity, then both directions within that thread.
inline unsigned feedRows(Screen screen,const Record& thread,const Model& m,unsigned* rows) {
  unsigned count=0;
  if(!m.messages.history)return 0;
  const unsigned size=std::min(unsigned(m.messages.history_count),unsigned(tunnel::messaging::HistoryCount));
  for(unsigned i=0;i<size;++i) {
    const auto& r=m.messages.history[i];
    if(r.protocol!=m.messages.protocol || r.direct==(screen==Screen::Chat))continue;
    if(screen==Screen::Thread && !samePeer(r,thread))continue;
    bool listed=false;
    if(screen==Screen::Directs)
      for(unsigned j=0;j<count;++j)if(samePeer(r,m.messages.history[rows[j]]))listed=true;
    if(!listed)rows[count++]=i;
  }
  return count;
}
inline const Record* latestChannel(const Model& m) {
  unsigned rows[tunnel::messaging::HistoryCount];
  if(m.messages.active && feedRows(Screen::Chat,Record{},m,rows))return &m.messages.history[rows[0]];
  return nullptr;
}
inline unsigned dmCount(const Model& m) {
  unsigned rows[tunnel::messaging::HistoryCount];
  return feedRows(Screen::Directs,Record{},m,rows);
}
inline Result compose(State& s,const Model& m,int target) {
  s.composing=true;s.compose_protocol=m.messages.protocol;s.target=target;s.compose_from=s.screen;
  if(m.messages.tx_enabled)return Result::Edit;
  s.resume_compose=true;s.screen=Screen::TxConfirm;
  return Result::None;
}
inline Result reply(State& s,const Model& m) {
  if(s.record.protocol!=m.messages.protocol || !m.messages.active) {
    std::snprintf(s.error,sizeof(s.error),"Reopen this chat on its network");return Result::None;
  }
  if(!s.record.direct)return compose(s,m,-1);
  for(unsigned i=0;m.messages.contacts && i<std::min(unsigned(m.messages.contact_count),unsigned(tunnel::messaging::ContactCount));++i) {
    const auto& c=m.messages.contacts[i];
    if(c.protocol==s.record.protocol && c.node==s.record.peer && !std::memcmp(c.public_key,s.record.peer_key,32)) {
      if(canDirect(c)){s.contact=c;s.selected=i;s.contact_stale=false;return compose(s,m,int(i));}
      break;
    }
  }
  std::snprintf(s.error,sizeof(s.error),"Review this peer's key in Contacts");
  return Result::None;
}
inline void refreshContact(State& s,const Model& m) {
  if(s.screen!=Screen::Contact && s.screen!=Screen::Trust)return;
  const Contact* current=m.messages.contacts && s.selected<std::min(unsigned(m.messages.contact_count),unsigned(tunnel::messaging::ContactCount))?
      &m.messages.contacts[s.selected]:nullptr;
  if(!current || current->node!=s.contact.node || current->protocol!=s.contact.protocol ||
      std::memcmp(current->public_key,s.contact.public_key,32))s.contact_stale=true;
  if(s.contact_stale) {
    s.contact.trusted=false;
    std::snprintf(s.error,sizeof(s.error),"Contact changed; reopen from Contacts");
    return;
  }
  // An asynchronous trust save may succeed or fail without leaving this view.
  // Refresh its result only for the exact identity the user opened; never
  // replace the fingerprint under an in-progress review or confirmation.
  s.contact.trusted=current->trusted;s.contact.key_changed=current->key_changed;
}
inline void refreshRecord(State& s,const Model& m) {
  // Start/stop may pause or restore BLE asynchronously. A queued request is
  // not proof that the selected protocol obtained radio ownership.
  if(s.screen==Screen::Mode && s.pending_protocol!=Protocol::Unknown) {
    if(m.messages.active && m.messages.protocol==s.pending_protocol && !m.messages_transitioning) {
      s.pending_protocol=Protocol::Unknown;s.screen=Screen::Chat;s.error[0]=0;
    } else if(m.messages_transitioning)std::snprintf(s.error,sizeof(s.error),"Preparing messaging; please wait");
    else s.error[0]=0; // A rejected start leaves Mode and the main-loop notice visible.
  }
  refreshContact(s,m);
  if(s.screen!=Screen::Detail || !m.messages.history)return;
  for(unsigned i=0;i<std::min(unsigned(m.messages.history_count),unsigned(tunnel::messaging::HistoryCount));++i) {
    const auto& r=m.messages.history[i];
    if(r.id==s.record.id && samePeer(r,s.record) && r.direct==s.record.direct && r.outgoing==s.record.outgoing && !std::strcmp(r.name,s.record.name) && !std::strcmp(r.text,s.record.text)) {
      s.record.delivery=r.delivery;s.record.authenticated=r.authenticated;return;
    }
  }
}
inline unsigned count(const State& s,const Model& m) {
  switch(s.screen) {
    case Screen::Mode:return m.running?1:m.saving?0:4;
    case Screen::Chat:case Screen::Directs:case Screen::Thread: {
      unsigned rows[tunnel::messaging::HistoryCount];
      return feedRows(s.screen,s.record,m,rows);
    }
    case Screen::Detail:return 1;
    case Screen::Menu:return 9;
    case Screen::Inbox:return m.messages.history?std::min(unsigned(m.messages.history_count),unsigned(tunnel::messaging::HistoryCount)):0;
    case Screen::Contacts:return m.messages.contacts?std::min(unsigned(m.messages.contact_count),unsigned(tunnel::messaging::ContactCount)):0;
    case Screen::Contact:return 3;
    case Screen::Trust:case Screen::TxConfirm:return 2;
    case Screen::Settings:return 5;
    default:return 0;
  }
}
inline void row(const State& s,unsigned i,const Model& m,char* out,size_t size) {
  out[0]=0;
  if(i>=count(s,m))return;
  switch(s.screen) {
    case Screen::Chat:case Screen::Directs:case Screen::Thread: {
      unsigned rows[tunnel::messaging::HistoryCount];
      feedRows(s.screen,s.record,m,rows);
      const auto& r=m.messages.history[rows[i]];
      const char* name=r.outgoing && s.screen!=Screen::Directs?"You":r.name[0]?r.name:"Peer";
      std::snprintf(out,size,"%.12s: %.20s",name,r.text);break;
    }
    case Screen::Detail:std::snprintf(out,size,"%s",s.record.direct?"Reply privately":"Reply to channel");break;
    case Screen::Mode: {
      const char* names[]={"Meshtastic / saved channel","MeshCore / saved channel","Meshtastic / LongFast public","Meshtastic / LongTurbo public"};
      std::snprintf(out,size,"%s",m.running?"Stop + save capture":names[i]);break;
    }
    case Screen::Menu: {
      const char* names[]={"Inbox / sent messages","Write to channel","Contacts / private message","Messaging settings",m.messages.tx_enabled?"TX enabled - turn OFF":"Enable transmission (TX)","Announce my identity","My identity / radio","Change protocol","Stop messages / Home"};
      std::snprintf(out,size,"%s",names[i]);break;
    }
    case Screen::Inbox: {
      const auto& r=m.messages.history[i];
      std::snprintf(out,size,"%s %.14s: %.17s",r.outgoing?">":"<",r.name[0]?r.name:r.direct?"Private":"Channel",r.text);break;
    }
    case Screen::Contacts: {
      const auto& c=m.messages.contacts[i];
      std::snprintf(out,size,"%s %.26s",c.key_changed?"CHANGED":c.trusted?"TRUSTED":"VERIFY",c.name[0]?c.name:"Unnamed contact");break;
    }
    case Screen::Contact: {
      const char* names[]={canDirect(s.contact)?"Write private message":"Private: verify key first","Review / trust public key","Forget contact"};
      std::snprintf(out,size,"%s",names[i]);break;
    }
    case Screen::Trust:std::snprintf(out,size,"%s",i?"I verified this key - TRUST":"Cancel / keep untrusted");break;
    case Screen::TxConfirm:std::snprintf(out,size,"%s",i?"Enable TX for this session":"Cancel / keep TX off");break;
    case Screen::Settings:std::snprintf(out,size,"%s",settingNames[i]);break;
    default:break;
  }
}
inline const char* title(const State& s) {
  switch(s.screen) {
    case Screen::Mode:return "MESSAGES";
    case Screen::Chat:return "CHANNEL CHAT";
    case Screen::Directs:return "DIRECT MESSAGES";
    case Screen::Thread:return "PRIVATE CHAT";
    case Screen::Menu:return "CHAT OPTIONS";
    case Screen::Inbox:return "INBOX";
    case Screen::Detail:return "MESSAGE";
    case Screen::Contacts:return "CONTACTS";
    case Screen::Contact:return "CONTACT";
    case Screen::Trust:return "VERIFY KEY";
    case Screen::Settings:return "MSG SETUP";
    case Screen::TxConfirm:return "ENABLE TX?";
    case Screen::Identity:return "MY IDENTITY";
  }return "MESSAGES";
}
inline void open(State& s,const Model& m) {s=State{};s.screen=m.messages.active?Screen::Chat:Screen::Mode;}
inline Result back(State& s,Handler emit) {
  s.error[0]=0;
  switch(s.screen) {
    case Screen::Chat:return Result::Exit; // Keep receiving while the operator browses Home or Wardriver.
    case Screen::Mode:s.pending_protocol=Protocol::Unknown;if(emit)emit(Action::StopMessages,0,"");return Result::Exit;
    case Screen::Detail:s.screen=s.list;break;
    case Screen::Menu:case Screen::Directs:s.screen=Screen::Chat;break;
    case Screen::Thread:s.screen=Screen::Directs;break;
    case Screen::Contacts:s.screen=s.contact_parent;break;
    case Screen::TxConfirm:s.screen=s.resume_compose?s.compose_from:Screen::Menu;s.resume_compose=false;break;
    case Screen::Contact:s.screen=Screen::Contacts;break;
    case Screen::Trust:s.screen=Screen::Contact;break;
    default:s.screen=Screen::Menu;break;
  }return Result::None;
}
inline Result choose(State& s,unsigned i,const Model& m,Handler emit) {
  if(i>=count(s,m))return Result::None;
  s.error[0]=0;
  switch(s.screen) {
    case Screen::Mode:
      if(m.running){if(emit)emit(Action::StopCapture,0,"");break;}
      if(m.messages_transitioning) {std::snprintf(s.error,sizeof(s.error),"Restoring or preparing radio; wait");break;}
      if(m.messages.active) {
        if(i<2 && m.messages.protocol==Protocol(i+1))s.screen=Screen::Chat;
        else std::snprintf(s.error,sizeof(s.error),"Stop current Messages mode first");
        break;
      }
      s.pending_protocol=i==1?Protocol::MeshCore:Protocol::Meshtastic;
      if(emit)emit(Action::StartMessages,int(s.pending_protocol),i==2?"LONG_FAST":i==3?"LONG_TURBO":"");
      break;
    case Screen::Chat:case Screen::Directs:case Screen::Thread: {
      unsigned rows[tunnel::messaging::HistoryCount];
      feedRows(s.screen,s.record,m,rows);
      s.record=m.messages.history[rows[i]];
      if(s.screen==Screen::Directs)s.screen=Screen::Thread;
      else {s.list=s.screen;s.screen=Screen::Detail;}
      break;
    }
    case Screen::Detail:return reply(s,m);
    case Screen::Menu:
      if(i==0)s.screen=Screen::Inbox;
      else if(i==1)return compose(s,m,-1);
      else if(i==2){s.contact_parent=Screen::Menu;s.screen=Screen::Contacts;}
      else if(i==3)s.screen=Screen::Settings;
      else if(i==4) {if(m.messages.tx_enabled) {if(emit)emit(Action::ToggleMessageTx,0,"");}else s.screen=Screen::TxConfirm;}
      else if(i==5) {if(emit)emit(Action::AnnounceIdentity,0,"");}
      else if(i==6)s.screen=Screen::Identity;
      else if(i==7) {s.pending_protocol=Protocol::Unknown;if(emit)emit(Action::StopMessages,0,"");s.screen=Screen::Mode;}
      else {if(emit)emit(Action::StopMessages,0,"");return Result::Exit;}
      break;
    case Screen::Inbox:s.list=Screen::Inbox;s.record=m.messages.history[i];s.screen=Screen::Detail;break;
    case Screen::Contacts:s.contact=m.messages.contacts[i];s.selected=i;s.contact_stale=false;s.screen=Screen::Contact;break;
    case Screen::Contact:
      refreshContact(s,m);if(s.contact_stale)break;
      if(i==0) {
        if(!canDirect(s.contact)) {std::snprintf(s.error,sizeof(s.error),"Verify the current public key first");break;}
        if(s.contact.protocol!=m.messages.protocol) {std::snprintf(s.error,sizeof(s.error),"Select this contact's protocol first");break;}
        return compose(s,m,int(s.selected));
      }
      if(i==1)s.screen=Screen::Trust;
      else if(i==2) {char key[65];fingerprint(s.contact,key);if(emit)emit(Action::ForgetContact,int(s.selected),key);s.screen=Screen::Contacts;}
      break;
    case Screen::Trust:
      if(i) {
        refreshContact(s,m);if(s.contact_stale)break;
        if(hasKey(s.contact)) {char key[65];fingerprint(s.contact,key);if(emit)emit(Action::TrustContact,int(s.selected),key);}
      }
      s.screen=Screen::Contact;break;
    case Screen::Settings:s.composing=false;s.setting=i;return Result::Edit;
    case Screen::TxConfirm: {
      const bool resume=s.resume_compose;
      s.resume_compose=false;s.screen=resume?s.compose_from:Screen::Menu;
      if(i && emit && m.messages.active && (!resume || s.compose_protocol==m.messages.protocol)) {
        emit(Action::ToggleMessageTx,1,"");if(resume)return Result::Edit;
      }
      break;
    }
    default:break;
  }return Result::None;
}
inline size_t editLimit(const State& s) {return s.composing?120:s.setting==0?31:s.setting==1?39:s.setting==4?1:64;}
inline bool secret(const State& s) {return !s.composing && (s.setting==2||s.setting==3);}
// Write, channel/DM switch, and options stay in the same positions as new messages arrive.
inline Result feedAction(State& s,unsigned action,const Model& m) {
  s.error[0]=0;
  if(action==0) {
    if(s.screen==Screen::Thread)return reply(s,m);
    if(s.screen==Screen::Directs){s.contact_parent=Screen::Directs;s.screen=Screen::Contacts;return Result::None;}
    return compose(s,m,-1);
  }
  if(action==1)s.screen=s.screen==Screen::Chat?Screen::Directs:Screen::Chat;
  else s.screen=Screen::Menu;
  return Result::None;
}
inline const char* editTitle(const State& s) {return s.composing?(s.target<0?"Channel message":"Private message"):settingNames[s.setting];}
inline bool submit(State& s,const char* value,const Model& m,Handler emit) {
  s.error[0]=0;
  if(s.composing) {
    if(!value[0]) {std::snprintf(s.error,sizeof(s.error),"Type a message before sending");return false;}
    if(std::strlen(value)>tunnel::messaging::TextBytes) {std::snprintf(s.error,sizeof(s.error),"Message exceeds 120 bytes");return false;}
    if(!m.messages.active || !m.messages.tx_enabled) {std::snprintf(s.error,sizeof(s.error),"Enable TX in Messages before sending");return false;}
    if(s.compose_protocol!=m.messages.protocol) {std::snprintf(s.error,sizeof(s.error),"Protocol changed; reopen the conversation");return false;}
    if(s.target>=0) {
      if(!m.messages.contacts||unsigned(s.target)>=std::min(unsigned(m.messages.contact_count),unsigned(tunnel::messaging::ContactCount))){std::snprintf(s.error,sizeof(s.error),"Contact changed; reopen the conversation");return false;}
      const auto& current=m.messages.contacts[s.target];
      if(current.protocol!=s.contact.protocol||current.protocol!=m.messages.protocol||current.node!=s.contact.node||
          std::memcmp(current.public_key,s.contact.public_key,32)||!canDirect(current)){
        std::snprintf(s.error,sizeof(s.error),"Contact changed; review its public key");return false;
      }
    }
    if(emit)emit(Action::SendMessage,s.target,value);
    if(s.target>=0 && s.compose_from!=Screen::Menu) {
      s.record=Record{};s.record.direct=true;s.record.protocol=s.contact.protocol;s.record.peer=s.contact.node;
      std::memcpy(s.record.peer_key,s.contact.public_key,32);
      std::snprintf(s.record.name,sizeof(s.record.name),"%s",s.contact.name);
      s.screen=Screen::Thread;
    } else s.screen=s.compose_from==Screen::Menu?Screen::Inbox:Screen::Chat;
  } else {
    const size_t length=std::strlen(value);
    bool valid=length<=editLimit(s);
    for(size_t i=0;i<length;++i)valid=valid && value[i]>=32 && value[i]<=126;
    if(s.setting==0)valid=valid && length && !std::strchr(value,':');
    if(s.setting==2||s.setting==3) {
      valid=valid && (!length || length==32 || length==64);
      for(size_t i=0;i<length;++i)valid=valid && ((value[i]>='0'&&value[i]<='9')||(value[i]>='a'&&value[i]<='f')||(value[i]>='A'&&value[i]<='F'));
    }
    if(s.setting==4)valid=valid && length==1 && value[0]>='0' && value[0]<='7';
    if(!valid) {std::snprintf(s.error,sizeof(s.error),"%s",s.setting==0?"Name: 1-31 characters, no colon":s.setting==4?"Meshtastic hop limit: 0-7":s.setting==2||s.setting==3?"Key: 32/64 hex digits, or blank":"Channel: at most 39 characters");return false;}
    if(emit)emit(Action::SaveMessagingSetting,int(s.setting),value);
    s.screen=Screen::Settings;
  }return true;
}
} }
