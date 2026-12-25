# Managed personal ruck (0.15 development only)
This is a host-owned native custody stage for the matched OpenXRay development
build, not a retail-ready inventory or permission to expose stock object events.
The ordinary starter/profile and observer action modes are unchanged.

With the existing managed-host preparation, body, campaign and paired local
drop-in modes enabled, set `OXRMP_HOST_OBSERVER_ITEMS=managed-first` only for
an explicitly new member. Use `managed-returning` on return. A new managed
kit has one medkit, two bandages, bread and a known zero balance. An existing
weapon-bearing or unknown-balance starter is **not converted or replaced**.
A missing checkpoint on return never grants a replacement kit.

The protected host-side actor holds separate stock CInventory items and CSE
children for six ordinary, pristine, single-use supplies. Each has a real
server ID and lifetime, exact local parent/ruck/backlink and server parent/owner,
and is excluded from stock peer export. Quest, scripted or unknown section
recipes and unrepresentable profiles are refused. There are no peer-selected
stock IDs/section names, inventory events, Lua callbacks, or actor0 mutations.
The stock frontend inventory UI is not populated by this code.

Before native teardown the owner captures the bag and mirrored currency; an exact
reconnect can restore its retained state, and only the verified common writer can
seal it to a new checkpoint. A terminal/unrepresentable state is not a new
checkpoint: old durable groups survive. No individual or solo file is overwritten.
While held, a frozen host route can read the exact same live bag without retiring it.
Neither these observations nor an enrolled starter are portable authorization
to give rewards, use items or transfer them between active players.

The native withdrawal primitive temporarily removes exactly one unit of an
existing stack from both stock inventory lists and its CSE parent link. Its
original pointers, server ID and independent lifetime stay guarded. During the
withdrawal no checkpoint or predicate can mistake the smaller bag for a final
state. Only the exact one-shot local receipt can restore the same unit into its
original position; retiring its actor cancels a pending transaction. Wrong
births, stale receipts and double restores fail. This is **not a visible world
drop or a pickup by another player**. It is not exposed as such in the menu.
The public boundary still requires a genuine ordinarily spawned local object
and ALife world CSE whose lifespan and saved ownership do not depend on the
managed actor; one must not send the private item or manufacture a ground proxy.

Regression targets: `pending_inventory_actions`, `native_guest_lifecycle_default`,
`native_guest_lifecycle_fixture` and the optional matched Linux cold target
`oxrmp_check_managed_stock_supplies`. Two GOG processes and a campaign
playthrough remain separate acceptance checks.
