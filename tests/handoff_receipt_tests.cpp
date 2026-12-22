#include "oxrmp/handoff_receipts.hpp"
#include "oxrmp/handoff_recovery.hpp"
using namespace oxrmp::handoff_receipts;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
 using oxrmp::handoff::generated_name;
 CHECK(generated_name("bandage","bandage0007",7)&&generated_name("medkit","medkit10567",10567));
 CHECK(!generated_name("medkit","story_doctor_supplies",7)&&!generated_name("medkit","medkit0008",7)&&
       !generated_name("medkit","medkit7",7)&&!generated_name("medkit","medkit65535",65535));
 w::Packet p{w::Stage::consented,1,123,1,2,900,oxrmp::handoff::Section::bandage,0x3f123456u,1,1};
 Batch a;CHECK(add(a,{p,1})&&!add(a,{p,1}));auto bytes=encode(a);auto decoded=decode(bytes.data(),bytes.size());
 CHECK(decoded&&decoded->count==1&&decoded->rows[0].local==1&&w::equivalent(decoded->rows[0].p,p));
 for(std::size_t n=0;n<bytes.size();++n)CHECK(!decode(bytes.data(),n));
 auto bad=bytes;bad[4]++;CHECK(!decode(bad.data(),bad.size()));bad=bytes;bad[16]=static_cast<unsigned char>(w::Stage::verify);
 CHECK(!decode(bad.data(),bad.size()));bad=bytes;bad[5]=2;bad.insert(bad.end(),bytes.begin()+8,bytes.end());CHECK(!decode(bad.data(),bad.size()));
 auto g=generation();replace(decoded,true);CHECK(generation()!=g&&restored_state()==Restored::valid);
 saved_content(12345);loaded_content(12345);CHECK(restored_state()==Restored::valid);replace(decoded,true);loaded_content(54321);CHECK(restored_state()==Restored::stale);
 replace({},true);CHECK(restored_state()==Restored::invalid&&!snapshot().count);replace({},false);CHECK(restored_state()==Restored::none);
 for(unsigned i=0;i<32;++i){p.tx=10+i;remember(p,2);}CHECK(snapshot().count==16&&snapshot().rows[0].p.tx==26);
 // These are simulated native proofs, not a physical two-copy playtest.
 Stamp source{p.tx,104,NativeEvidence::unchanged,true},target{p.tx,105,NativeEvidence::unchanged,true};
 CHECK(classify({p,1},source,target,104,105)==Recovery::no_item_change);
 target.observed=NativeEvidence::credit_recorded;CHECK(classify({p,1},source,target,104,105)==Recovery::quarantine_receiver_credited);
 source.observed=NativeEvidence::debit_recorded;target.observed=NativeEvidence::unknown;CHECK(classify({p,1},source,target,104,105)==Recovery::quarantine_source_debited);
 target.observed=NativeEvidence::credit_recorded;CHECK(classify({p,1},source,target,104,105)==Recovery::verified_both);
 CHECK(classify({p,1},source,target,103,105)==Recovery::quarantine_restore);target.independently_verified=false;
 CHECK(classify({p,1},source,target,104,105)==Recovery::quarantine_unproven);
 p.stage=w::Stage::verify;p.tx=34;Batch none;CHECK(!add(none,{p,2}));
}
