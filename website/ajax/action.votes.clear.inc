<?php   // awardid
require_once('inc/voterid.inc');
require_once('inc/json-awards.inc');

if (have_permission(EDIT_AWARDS_PERMISSION)) {
  try {
    $n = clear_votes_for_award($_POST['awardid']);
    record_action(array('action' => 'votes.*clear', 'awardid' => $_POST['awardid'],
                        'nvotes' => $n));
    json_success();
    json_out('nvotes', $n);
  } catch (Exception $e) {
    json_failure('sql', $e->getMessage());
  }
} else {
  json_not_authorized();
}
?>
