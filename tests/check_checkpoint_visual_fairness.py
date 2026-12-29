"""Source/queue-model check. These are ENet enqueue opportunities, not a live VPN test."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
def read(path):
    return (root / path).read_text(encoding="utf-8-sig")
def ordered(s, *tokens):
    i = 0
    for token in tokens:
        i = s.index(token, i) + len(token)

impl = read("net/src/checkpoint_native_scene_endpoint.inc")
fields = read("net/src/checkpoint_transfer_impl.inc")
detail = read("net/src/checkpoint_native_scene_detail_impl.inc")
policy = read("net/src/checkpoint_disposable_budget.hpp")
ordered(fields, "struct CheckpointMotionPeer", "bool death_first{true}", "detail_near_sequence{}")
ordered(impl, "for(auto& item:p_->checkpoint_peers)", "auto& state=row.control", "checkpoint_scene_host_open(row,now)",
        "if(p_->checkpoint_scene_send(", "if(!complete)continue;", "const auto death_before=state.death_sequence",
        "checkpoint_scene_death_publish(", "checkpoint_scene_detail_publish(", "if(state.death_first){send_death();send_detail();}",
        "else{send_detail();send_death();}", "if(state.death_subscription&&state.detail_subscription)",
        "next_death_first(state.death_first,", "state.death_sequence!=death_before,state.detail_near_sequence!=near_before)")
ordered(detail, "const auto page_index=rd::page_rank", "if(!checkpoint_scene_detail_send(", "continue;", "++state.detail_sequence;",
        "if(!page_index)state.detail_near_sequence=state.detail_sequence;")
ordered(policy, "next_death_first(bool prior,bool death_sent,bool near_sent)", "return death_sent!=near_sent?!death_sent:!prior;")

# Actual ENet reserve used by production: upper bound on fragment commands.
def cost(n, mtu):
    return 1 + (n - 1) // (mtu - 64)
def frame(first, queue, mtu, death, pages):
    results = [False,False]  # captures only whole death and nearest detail, not cheap far pages
    for kind in ([0,1] if first else [1,0]):
        packets = [death] if kind == 0 else pages
        for index, n in enumerate(packets):
            demand = cost(n, mtu)
            if demand <= 24 - queue:
                queue += demand
                if index == 0:
                    results[kind] = True
    assert queue <= 24
    dead,near = results
    return tuple(results), (not dead if dead != near else not first)
# MTU 576: a 4-fragment OF and a 5-fragment near OD each fit alone after
# a dense complete OY, but never together. Cheap far pages still fit after OF.
for mtu in (576, 1400):
    unit = mtu - 64
    args = (16, mtu, unit*4, [unit*5, unit])
    assert [frame(True,*args)[0] for _ in range(6)] == [(True,False)]*6  # old order starves nearby living detail
    for backlog in (16,17):
        first = True
        for turn in range(12):
            result,first = frame(first,backlog,mtu,args[2],args[3])
            assert result == ((True,False) if turn%2==0 else (False,True))
    # Oversized near page + cheaper far pages must not masquerade as servicing near.
    assert frame(False,20,mtu,unit*3,[unit*5,unit*2])[0] == (False,False)
    assert frame(True,20,mtu,unit*3,[unit*5,unit*2])[0] == (True,False)
    assert frame(True,0,mtu,args[2],args[3])[0] == (True,True)
print("CHECKPOINT_VISUAL_FAIRNESS_OK independent death/nearest living opportunities after each complete OY; model MTU 576/1400")
