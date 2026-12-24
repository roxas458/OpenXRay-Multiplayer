-- Test-only explicit participant context for the generated copy of pinned
-- xr_logic. This does not install a script, create an actor or grant a task.
-- The eventual native caller must own the context (not a remote Lua table).
local function oxrmp_plain(t) return type(t)=="table" and getmetatable(t)==nil end
local function oxrmp_size(t,cap)
    if not oxrmp_plain(t) then return nil end
    local max,count=0,0
    for k in pairs(t) do
        if type(k)~="number" or k<1 or k>cap or k~=math.floor(k) then return nil end
        max=math.max(max,k);count=count+1
    end
    if count~=max then return nil end
    return count
end
local function oxrmp_name(s)
    return type(s)=="string" and #s>0 and #s<=128 and string.match(s,"^[%w_@%.%-]+$")~=nil
end
local function oxrmp_params(p)
    if p==nil then return nil,true end
    local n=oxrmp_size(p,8);if not n then return nil,false end
    local copy={}
    for i=1,n do
        local v=p[i]
        if type(v)=="string" then if #v>128 or string.find(v,"%z") then return nil,false end
        elseif type(v)=="number" then if v~=v or v < -1000000000 or v>1000000000 then return nil,false end
        else return nil,false end
        copy[i]=v
    end
    return copy,true
end
-- Snapshot the fixed host-authored rules before any predicate. No global
-- xr_conditions/xr_effects lookup in this mode, even for an inverted condition.
-- One opaque or malformed row rejects the entire invocation before commit.
local function oxrmp_prepare_condlist(actor,npc,source,ctx)
    if not oxrmp_plain(ctx) or (type(actor)~="table" and type(actor)~="userdata") or
       (type(npc)~="table" and type(npc)~="userdata") or not rawequal(ctx.participant,actor) or
       not rawequal(ctx.npc,npc) or (type(ctx.story)~="table" and type(ctx.story)~="userdata") or rawequal(ctx.story,actor) or
       type(ctx.story.has_info)~="function" or not oxrmp_plain(ctx.predicates) or
       not oxrmp_plain(ctx.effects) or type(ctx.commit)~="function" then return nil,nil,"context" end
    local count=oxrmp_size(source,64);if not count then return nil,nil,"unsupported" end
    local normalized,predicates={},{}
    for i=1,count do
        local raw=source[i]
        if not oxrmp_plain(raw) or not oxrmp_name(raw.section) then return nil,nil,"unsupported" end
        local checks=oxrmp_size(raw.infop_check,32);local sets=oxrmp_size(raw.infop_set,32)
        if not checks or not sets then return nil,nil,"unsupported" end
        local c={section=raw.section,infop_check={},infop_set={}}
        for j=1,checks do
            local r=raw.infop_check[j]
            if not oxrmp_plain(r) or r.prob~=nil then return nil,nil,"unsupported" end
            if r.func~=nil then
                local args,ok=oxrmp_params(r.params)
                if not oxrmp_name(r.func) or type(r.expected)~="boolean" or r.name~=nil or r.required~=nil or
                   type(ctx.predicates[r.func])~="function" or not ok then return nil,nil,"unsupported" end
                predicates[r.func]=ctx.predicates[r.func]
                c.infop_check[j]={func=r.func,expected=r.expected,params=args}
            elseif not oxrmp_name(r.name) or type(r.required)~="boolean" or r.expected~=nil or r.params~=nil then return nil,nil,"unsupported"
            else c.infop_check[j]={name=r.name,required=r.required} end
            for k in pairs(r) do if k~="func" and k~="name" and k~="expected" and k~="required" and k~="params" then return nil,nil,"unsupported" end end
        end
        local effect_count=0
        for j=1,sets do
            local r=raw.infop_set[j];if not oxrmp_plain(r) or r.prob~=nil then return nil,nil,"unsupported" end
            if r.func~=nil then
                local args,ok=oxrmp_params(r.params);effect_count=effect_count+1
                if effect_count>1 or not oxrmp_name(r.func) or r.expected~=true or r.name~=nil or r.required~=nil or
                   ctx.effects[r.func]~=true or not ok then return nil,nil,"unsupported" end
                c.infop_set[j]={kind="effect",name=r.func,params=args}
            elseif not oxrmp_name(r.name) or type(r.required)~="boolean" or r.expected~=nil or r.params~=nil then return nil,nil,"unsupported"
            else c.infop_set[j]={kind="info",name=r.name,required=r.required} end
            for k in pairs(r) do if k~="func" and k~="name" and k~="expected" and k~="required" and k~="params" then return nil,nil,"unsupported" end end
        end
        for k in pairs(raw) do if k~="section" and k~="infop_check" and k~="infop_set" then return nil,nil,"unsupported" end end
        normalized[i]=c
    end
    return normalized,predicates
end
