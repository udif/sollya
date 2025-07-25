<?php
 include("current-release.php");
 $re = "/sollya-([^-]*)\/(.*)/";
 preg_match_all($re, $_SERVER["REQUEST_URI"], $info);
 $do_print = 0;
 if (count($info) == 3) {
   $version = $info[1][0];
   $target = $info[2][0];
   $newtarget = "../sollya-".$current_version."/".$target;
   if (($version != "current") && ($version != "weekly") && ($version != $current_version)) {
     $do_print = 1;
   }
 }
 if ($do_print) {
?>
<div id="disclaimer" style="background-color: #cd8282; padding: 10px 10px 10px 10px; border: 2px solid #bc2122; border-radius: 5px;">
  <h1 style="margin: 0; padding: 0; color: #bc2122;">WARNING</h1>
  <p>You are currently looking at the documentation of an outdated version of Sollya. To see the current version of the documentation, <a href="<?php echo($newtarget); ?>">go here.</a></p>
</div>
<?php
 }
?>
