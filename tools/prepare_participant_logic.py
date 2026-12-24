"""Generate a disposable, TEST-ONLY participant-context copy of pinned xr_logic.

The actual unscoped function body stays byte-for-byte unchanged. For explicit
context we reuse its exact condition-selection prefix, not its effect loop:
canonical info comes from story, audited predicates receive participant/NPC,
and a complete typed effect/info plan goes to an atomic host commit boundary.
No installed script or engine runtime is modified by this tool.
"""
import argparse
import hashlib
from pathlib import Path

PIN_SHA = "affccdccf4db5cf2ead5c2390a991e342412dcfaa7ef9efcbb539213cf687d28"
HEADER = b"function pick_section_from_condlist(actor, npc, condlist)"


def replace_once(src, old, new):
    if src.count(old) != 1:
        raise ValueError(f"unexpected stock selection anchor: {old[:80]!r}")
    return src.replace(old, new, 1)


def generate(source, helper):
    if hashlib.sha256(source).hexdigest() != PIN_SHA:
        raise ValueError("unexpected xr_logic bytes: only the pinned OpenXRay source is supported")
    # The first occurrence is an old commented prototype; locate the real
    # function by its exact body prefix. Preserve the byte encoding of the pin.
    start = source.rfind(HEADER + b"\n\tlocal rval = nil")
    if start < 0:
        raise ValueError("stock condlist function not found")
    effect_start = source.index(b"\t\tif infop_conditions_met then\n", start)
    prefix = source[start:effect_start]
    prefix = replace_once(prefix, HEADER, b"local function oxrmp_pick_participant_condlist(actor, npc, source, ctx)")
    setup = b'''
    local condlist, predicates, why = oxrmp_prepare_condlist(actor,npc,source,ctx)
    if not condlist then return nil,why end
    local story, commit = ctx.story, ctx.commit
    local predicate_valid = true
    local function checked_predicate(name,params)
        local value
        if params~=nil then value=predicates[name](actor,npc,params)
        else value=predicates[name](actor,npc) end
        if type(value)~="boolean" then predicate_valid=false;return false end
        return value
    end
    local function story_has_info(name)
        local value=story:has_info(name)
        if type(value)~="boolean" then predicate_valid=false;return false end
        return value
    end
'''
    prefix = replace_once(prefix, b"\n\tlocal rval = nil -- math.random(100)\n", b"\n" + setup)
    # Deterministic order, no probability draw in the narrowly supported mode.
    prefix = replace_once(prefix,b"pairs(condlist)",b"ipairs(condlist)")
    prefix = replace_once(prefix,b"pairs(cond.infop_check)",b"ipairs(cond.infop_check)")
    prob = prefix.index(b"\t\t\tif infop.prob then\n")
    after_prob = prefix.index(b"\t\t\telseif infop.func then\n",prob)
    prefix = prefix[:prob] + b"\t\t\tif infop.prob then return nil,\"unsupported\"\n" + prefix[after_prob:]
    missing = prefix.index(b"\t\t\t\tif not xr_conditions[infop.func] then\n")
    after_missing = prefix.index(b"\t\t\t\t--if xr_conditions[infop.func](actor, npc) then\n",missing)
    prefix = prefix[:missing] + prefix[after_missing:]
    prefix = replace_once(prefix,b"if xr_conditions[infop.func](actor, npc, infop.params) then",b"if checked_predicate(infop.func, infop.params) then")
    # Remove the old commented-out example before replacing the true call.
    prefix = replace_once(prefix,b"\t\t\t\t--if xr_conditions[infop.func](actor, npc) then\n",b"")
    prefix = replace_once(prefix,b"if xr_conditions[infop.func](actor, npc) then",b"if checked_predicate(infop.func, nil) then")
    prefix = replace_once(prefix,b"elseif has_alife_info(infop.name) then",b"elseif story_has_info(infop.name) then")
    if b"xr_conditions[" in prefix or b"math.random(" in prefix or b"db.actor" in prefix:
        raise ValueError("disallowed global dispatch remains in explicit stock selection")
    # The unmodified stock effect loop runs globals and can partially update
    # story state. A scoped call cannot enter it: one checked typed commit
    # must execute the entire plan, or no successful section is returned.
    clone = prefix + b'''
        if not predicate_valid then return nil,"invalid_predicate" end
        if infop_conditions_met then
            if commit(actor,npc,story,cond.section,cond.infop_set)~=true then return nil,"transaction_rejected" end
            if cond.section=="never" then return nil end
            return cond.section
        end
    end
    return nil
end

'''
    legacy_header = HEADER[:-1] + b", participant_context)\n    if participant_context~=nil then\n        return oxrmp_pick_participant_condlist(actor,npc,condlist,participant_context)\n    end"
    return source[:start] + helper + b"\n" + clone + legacy_header + source[start+len(HEADER):]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path);parser.add_argument("output",type=Path)
    args=parser.parse_args()
    if args.source.resolve()==args.output.resolve():
        parser.error("refuse in-place script modifications")
    if args.output.name!="xr_logic_participant_fixture.script":
        parser.error("output must be the test fixture basename, never installed xr_logic.script")
    helper=Path(__file__).with_name("participant_condlist_context.lua").read_bytes()
    patched=generate(args.source.read_bytes(),helper)
    args.output.parent.mkdir(parents=True,exist_ok=True)
    args.output.write_bytes(patched)

if __name__=="__main__":
    main()
