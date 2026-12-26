"""Static check of exact managed solver reservations used by pending party bodies."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return(r/n).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:
        at=s.find(t,i)
        assert at>=0,t
        i=at+len(t)
pending=read('adapters/openxray16/pending_resident_actor.hpp')
reservation=pending.split('dynamic_walk::Reservations reservations(',1)[1].split('void report(',1)[0]
ordered(reservation,'const observer_control::Scope& scope','const auto lease=book_.lease(token)',
    'book_.local_link(*lease)','observer_control::same(*link,links.members[i])','out.invalidate()',
    'managed_.held(*lease)','managed_.solved(scope,*lease,preparation_time(Clock::now()))',
    '!actual->role.alive()','!actual->solved.step','out.add(foot(actual->solved.seed))','out.invalidate();break;',
    'book_.observe(*lease','out.add(b.reserved_position())')
assert 'preparation_.current(' not in reservation
ordered(pending,'auto occupied=reservations(scope,links)','if(!occupied.complete())',
    'dynamic_walk::nearby_spawn','if(!occupied.add(*spawn))','book_.sync(scope,links,create,!frozen&&occupied.complete())',
    'neighbors=reservations(scope,links,&links.members[i].offer.token)',
    'cmd&&neighbors.complete()?dt:0.f','native::observer_feedback(*lease,*pose,b.walk_pitch())',
    'if(neighbors.complete())(void)preparation_.record','else preparation_.forget(*lease)',
    'return neighbors.complete()?dispatch_action')
native=read('adapters/openxray16/resident_dynamic_walk.hpp')
book=native.split('struct Reservations',1)[1].split('template<class Free>',1)[0]
ordered(book,'bool complete_=true','void invalidate()','complete_=false','count>=position.size()||!bounded_point(p)','invalidate();return false',
    'static bool retreat_peer','swept(from,from).intersect(swept(peer,peer,0.f))','radial=x*dx+z*dz','radial>=0.&&2.*radial+dx*dx+dz*dz>1.e-7',
    '!complete_||!bounded_point(from)||!bounded_point(to)','path.intersect(swept(position[i],position[i],0.f))&&!retreat_peer')
fixture=read('tests/native_host_residents.cpp')
ordered(fixture,'dynamic_walk::Reservations three','three.add(a)||!three.add(b)||!three.add(c)','three.allows(from,to)',
    '!three.allows(from,to)','three.invalidate()','three.complete()||three.allows(to,to)||three.add(to)')
print('PENDING_PARTY_RESERVATIONS_SOURCE_OK latest actual native solved sample, complete local footprints, no unknown-peer move or new spawn, outward overlap escape')
