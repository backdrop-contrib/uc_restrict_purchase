<?php
/**
 * @file
 * Regions settings page: the regions, which region each country is in, and
 * what checkout does when an item's SKU is not for the address's region.
 */

/**
 * Form builder for Store > Configuration > Regions.
 *
 * @see uc_restrict_purchase_regions_form_validate()
 * @see uc_restrict_purchase_regions_form_submit()
 * @ingroup forms
 */
function uc_restrict_purchase_regions_form($form, &$form_state) {
  $config = config('uc_restrict_purchase.regions');
  $regions = uc_restrict_purchase_regions();

  $form['help'] = array(
    '#type' => 'help',
    '#markup' => t('Put each country in a region, then add a <em>Region restriction</em> feature to a product (its Features tab) to say which regions each SKU may be bought for. At checkout, an item whose SKU is not for the region of the customer\'s address is switched to the matching SKU, or refused.'),
  );

  $form['regions'] = array(
    '#type' => 'fieldset',
    '#title' => t('Regions'),
    '#tree' => TRUE,
  );
  $form['regions']['list'] = array(
    '#theme' => 'uc_restrict_purchase_form_table',
    '#header' => array(t('Name'), t('Machine name'), t('Delete')),
    '#empty' => t('No regions yet.'),
  );
  foreach ($regions as $name => $label) {
    $form['regions']['list'][$name]['label'] = array(
      '#type' => 'textfield',
      '#title' => t('Name of @region', array('@region' => $name)),
      '#title_display' => 'invisible',
      '#default_value' => $label,
      '#size' => 30,
      '#required' => TRUE,
    );
    $form['regions']['list'][$name]['name'] = array(
      '#markup' => check_plain($name),
    );
    $form['regions']['list'][$name]['delete'] = array(
      '#type' => 'checkbox',
      '#title' => t('Delete @region', array('@region' => $name)),
      '#title_display' => 'invisible',
    );
  }
  $form['regions']['new_label'] = array(
    '#type' => 'textfield',
    '#title' => t('Add a region'),
    '#size' => 30,
    '#description' => t('For example: UK, Europe, World.'),
  );
  $form['regions']['new_name'] = array(
    '#type' => 'machine_name',
    '#required' => FALSE,
    '#maxlength' => 64,
    '#machine_name' => array(
      'source' => array('regions', 'new_label'),
      'exists' => 'uc_restrict_purchase_region_exists',
    ),
  );

  $region_options = array_map('check_plain', $regions);
  $form['default_region'] = array(
    '#type' => 'select',
    '#title' => t('Region for countries not listed below'),
    '#options' => array('' => t('- None -')) + $region_options,
    '#default_value' => $config->get('default_region'),
    '#description' => t('Countries left on "Default" below, and countries installed in the store later, are in this region. With none, they are in no region, and items restricted by region cannot be bought for them.'),
  );

  $countries = uc_country_option_list();
  $assigned = (array) $config->get('countries');
  $form['countries'] = array(
    '#type' => 'fieldset',
    '#title' => t('Countries'),
    '#description' => t('The countries installed in the store (<a href="!url">Countries and addresses</a>).', array('!url' => url('admin/store/settings/countries'))),
    '#collapsible' => TRUE,
    '#tree' => TRUE,
  );
  if (!$regions) {
    $form['countries']['#description'] .= ' ' . t('Add a region first.');
  }
  else {
    $form['countries']['list'] = array(
      '#theme' => 'uc_restrict_purchase_form_table',
      '#header' => array(t('Country'), t('Region')),
    );
    foreach ($countries as $country_id => $country_name) {
      $form['countries']['list'][$country_id]['name'] = array(
        '#markup' => check_plain($country_name),
      );
      $form['countries']['list'][$country_id]['region'] = array(
        '#type' => 'select',
        '#title' => t('Region of @country', array('@country' => $country_name)),
        '#title_display' => 'invisible',
        '#options' => array('' => t('Default')) + $region_options,
        '#default_value' => isset($assigned[$country_id]) && isset($regions[$assigned[$country_id]]) ? $assigned[$country_id] : '',
      );
    }
  }

  $form['checkout'] = array(
    '#type' => 'fieldset',
    '#title' => t('Checkout'),
  );
  $form['checkout']['address'] = array(
    '#type' => 'radios',
    '#title' => t('Address to check'),
    '#options' => array(
      'billing' => t('Billing address'),
      'delivery' => t('Delivery address, or the billing address when the order has nothing to ship'),
    ),
    '#default_value' => $config->get('address'),
  );
  $form['checkout']['action'] = array(
    '#type' => 'radios',
    '#title' => t('When an item\'s SKU is not for the address\'s region'),
    '#options' => array(
      'switch' => t('Switch it to the SKU in the same swap group that is for that region; refuse if there is none'),
      'refuse' => t('Refuse, and ask the customer to change it'),
    ),
    '#default_value' => $config->get('action'),
  );
  $form['checkout']['message_switch'] = array(
    '#type' => 'textarea',
    '#title' => t('Message when an item is switched'),
    '#default_value' => $config->get('message_switch'),
    '#rows' => 2,
    '#description' => t('Shown on the order review page. Placeholders: @product, @old (the options chosen), @new (the options it now has), @country, @region.'),
  );
  $form['checkout']['message_refuse'] = array(
    '#type' => 'textarea',
    '#title' => t('Message when an item is refused'),
    '#default_value' => $config->get('message_refuse'),
    '#rows' => 2,
    '#description' => t('Shown on the checkout page. Placeholders: @product, @option (the options chosen), @country, @region.'),
  );

  $form['actions'] = array('#type' => 'actions');
  $form['actions']['submit'] = array(
    '#type' => 'submit',
    '#value' => t('Save configuration'),
  );
  return $form;
}

/**
 * Machine name "exists" callback for a new region.
 */
function uc_restrict_purchase_region_exists($name) {
  $regions = uc_restrict_purchase_regions();
  return isset($regions[$name]);
}

/**
 * Form validation handler for uc_restrict_purchase_regions_form().
 *
 * A region cannot be deleted while a product feature uses it, or while it is
 * the default region.
 */
function uc_restrict_purchase_regions_form_validate($form, &$form_state) {
  $values = $form_state['values'];
  if (trim($values['regions']['new_label']) !== '' && $values['regions']['new_name'] === '') {
    form_set_error('regions][new_name', t('Enter a machine name for the new region.'));
  }
  foreach (uc_restrict_purchase_regions() as $name => $label) {
    if (empty($values['regions']['list'][$name]['delete'])) {
      continue;
    }
    if ($values['default_region'] === $name) {
      form_set_error('regions][list][' . $name . '][delete', t('%region is the region for countries not listed. Choose another first.', array('%region' => $label)));
    }
    $titles = array();
    foreach (uc_restrict_purchase_region_features() as $feature) {
      if (in_array($name, $feature->regions)) {
        $titles[$feature->nid] = l(node_load($feature->nid)->title, 'node/' . $feature->nid . '/edit/features');
      }
    }
    if ($titles) {
      form_set_error('regions][list][' . $name . '][delete', t('%region is used by the Region restriction feature of: !products. Remove it there first.', array(
        '%region' => $label,
        '!products' => implode(', ', $titles),
      )));
    }
  }
}

/**
 * Form submission handler for uc_restrict_purchase_regions_form().
 */
function uc_restrict_purchase_regions_form_submit($form, &$form_state) {
  $values = $form_state['values'];
  $regions = array();
  foreach (uc_restrict_purchase_regions() as $name => $label) {
    if (empty($values['regions']['list'][$name]['delete'])) {
      $regions[$name] = trim($values['regions']['list'][$name]['label']);
    }
  }
  if (trim($values['regions']['new_label']) !== '' && $values['regions']['new_name'] !== '') {
    $regions[$values['regions']['new_name']] = trim($values['regions']['new_label']);
  }

  // Only countries given a region are stored; the rest use the default.
  $countries = array();
  if (!empty($values['countries']['list'])) {
    foreach ($values['countries']['list'] as $country_id => $row) {
      $region = $row['region'];
      if (is_numeric($country_id) && $region !== '' && isset($regions[$region])) {
        $countries[$country_id] = $region;
      }
    }
  }

  config('uc_restrict_purchase.regions')
    ->set('regions', $regions)
    ->set('default_region', isset($regions[$values['default_region']]) ? $values['default_region'] : '')
    ->set('countries', $countries)
    ->set('address', $values['address'])
    ->set('action', $values['action'])
    ->set('message_switch', $values['message_switch'])
    ->set('message_refuse', $values['message_refuse'])
    ->save();
  backdrop_set_message(t('The configuration options have been saved.'));
}

/**
 * Returns HTML for a form table: one row per child element, one cell per
 * grandchild (in the order they were added).
 *
 * @param array $variables
 *   An associative array containing:
 *   - element: The form element, with #header and optionally #empty.
 *
 * @ingroup themeable
 */
function theme_uc_restrict_purchase_form_table($variables) {
  $element = $variables['element'];
  $rows = array();
  foreach (element_children($element) as $key) {
    $row = array();
    foreach (element_children($element[$key]) as $cell) {
      $row[] = backdrop_render($element[$key][$cell]);
    }
    $rows[] = $row;
  }
  return theme('table', array(
    'header' => $element['#header'],
    'rows' => $rows,
    'empty' => isset($element['#empty']) ? $element['#empty'] : '',
  ));
}
