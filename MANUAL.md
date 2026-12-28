# Restrict Purchase - manual

## On each product

*Product information* on the product's edit form has **Only these roles can
buy this product**. Users with any ticked role can buy it. Leave all
unticked to let anyone buy it. Saving the product with nothing ticked
removes the restriction.

Products saved by code (imports, bulk updates) keep their restriction
unless the code sets `$node->uc_restrict_purchase_roles`.

### A message and button of its own

Under the roles, **Message and button for users who cannot buy this product**
replaces the site-wide message and button for that product. Leave a part
empty to use the site-wide one.

- **Message**: links and simple formatting are allowed. It is also shown when
  an add to cart is refused and when the product is removed from a cart.
- **Button label / Button link**: fill in both or neither. This button shows
  to everyone who cannot buy the product, logged in or not. Links to account
  pages (`user/login`, `user/register`) return the user to the product.

For example, a "join" product for the *anonymous* role can send logged-in
members to the renewal product, and a "renewal" product for the
*authenticated* role can ask visitors to log in first.

The text is kept only while the product has a role ticked.

## Settings

*Store > Configuration > Products*, **Restrict purchase** tab:

| Setting | What it does |
|---|---|
| Roles ticked by default on new products | Pre-fills the roles on the add form for new products. Existing products are not changed. |
| Also hide the price | Hides the display, sell and list prices on the product page from users who cannot buy it. |
| Users who cannot buy the product see | **A message**, or **a button** with the message as help text below it. |
| Message | For example "Only full members can purchase these items." HTML is allowed. Also shown when an add to cart is refused. |
| Button label / Button link | For example "Log in to purchase" and `user/login`, or "Join" and your join page. A path on this site gets `?destination=` so the user returns to the product. Full URLs must start with http:// or https://. |
| Show the button to anonymous users only | On by default: a logged-in user without the role sees only the message (a login button is no use to them). Untick when the button leads to a join page. |
| On the product page, show the message or button in place of | Its position on the product page: the Add to cart button, the sell price or the display price. |

## Regions

For products whose SKUs are each sold to some places only, such as a
membership with UK, Europe and World prices, or an electrical item with a
UK, European or US mains plug (one SKU per plug; the customer is switched
to the plug for their address). The region is found from the address the
customer enters, not from their IP address.

1. **Store > Configuration > Regions** (`admin/store/settings/regions`):
   add the regions, choose the region for countries not listed, and put
   each country in a region. Only countries installed in the store are
   listed; countries installed later fall into the default region.
2. On the product, **Features** tab, add a **Region restriction** for each
   SKU (or one for "Any" SKU):
   - **Can be bought for addresses**: *only in these regions*, or *in every
     region except these* (for a product that must not be sold to some
     markets), and the regions.
   - **Swap group**: SKUs that are the same thing for different regions
     share a group, e.g. `1yr` on the UK, Europe and World one-year SKUs.
     Within a group each region can have only one SKU.
3. Back on the Regions page, under **Checkout**: which address to check
   (billing, or delivery when the order ships), what to do with a mismatch
   (switch or refuse) and the two messages.

At checkout, when the customer presses **Review order**, each restricted
item is checked against the region of the address country:

- **Switch**: the item is changed to the SKU in its swap group for that
  region - in the cart and the order - and the review page shows the
  message and the new total before anything is paid. An admin comment on
  the order records the change. With no matching SKU (or no swap group) the
  item is refused instead.
- **Refuse**: the customer stays on the checkout page with the message and
  changes the item in the cart.

A country in no region (no default set) cannot buy an item restricted to
"only these regions", but can buy one restricted to "every region except".

To stop a product being sold to some markets, add one Region restriction
for "Any" SKU, *every region except* those markets, and no swap group.
A region cannot be deleted while a product feature or the default uses it.

## Where it applies

- Product page: Add to cart (and the prices, if set) replaced.
- Catalog and Views "Add to cart" / "Buy it now" buttons: replaced by the
  message or button.
- Any add to cart (forms, `cart/add/...` links): refused with the message.
- The cart and checkout: an item the user can no longer buy (added before the
  product was restricted, or before the user lost the role, e.g. when a
  membership expires) is removed, with "<product> has been removed from your
  cart." and the message.

## Limits

- Prices shown in Views fields are not hidden.

## Styling

The block is a `div.uc-restrict-purchase` holding
`a.button.uc-restrict-purchase-button` and
`div.uc-restrict-purchase-message.description`.

## For developers

`uc_restrict_purchase_country_region($country_id)` gives the region machine
name of an Ubercart country (its own, else the default, else '').

`uc_restrict_purchase_allowed($node, $account = NULL)` returns whether an
account (default: the current user) may buy a loaded product.
