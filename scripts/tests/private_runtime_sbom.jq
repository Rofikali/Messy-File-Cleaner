# SPDX 2.3-shaped metadata-only inventory for unpublished CI image.
# Package records are dpkg metadata, not exhaustive analyzed file sets.
def metadata:
  {downloadLocation:"NOASSERTION", filesAnalyzed:false,
   licenseConcluded:"NOASSERTION", licenseDeclared:"NOASSERTION",
   copyrightText:"NOASSERTION"};
[inputs | select(length > 0) | . as $line | split("\t") as $row |
  if ($row | length) != 6 then error("invalid notice row")
  else {row:$row,line:$line} end] as $rows |
if ($rows|length)==0 then error("empty inventory") else . end |
([range(0; $rows|length) as $i | $rows[$i] as $entry |
  metadata + {SPDXID:("SPDXRef-Dpkg-" + ($i|tostring)),name:$entry.row[0],
    versionInfo:$entry.row[1],sourceInfo:$entry.line,
    comment:("architecture="+$entry.row[2]+"; notice_status="+$entry.row[3])}]) as $packages |
{
  spdxVersion:"SPDX-2.3", dataLicense:"CC0-1.0", SPDXID:"SPDXRef-DOCUMENT",
  name:"Messy-File-Cleaner private runtime package metadata",
  documentNamespace:$namespace,
  creationInfo:{created:$created,creators:["Tool: messy-file-cleaner-private-inventory"]},
  comment:"Unpublished scoped metadata observation; no exhaustive file analysis, resolved dependency graph, vulnerability assessment or license determination. dataLicense applies to SPDX document metadata only, not the project or components.",
  packages: ([metadata + {SPDXID:"SPDXRef-Image",name:"messy-file-cleaner:ci",
    comment:("local_image_config_id="+$image+"; checkout_revision="+$revision)},
    metadata + {SPDXID:"SPDXRef-Executable",name:"file-cleaner",
    comment:"Single observed executable represented as a metadata-only package",
    checksums:[{algorithm:"SHA256",checksumValue:$binary}]}] + $packages),
  relationships: ([{spdxElementId:"SPDXRef-DOCUMENT",relationshipType:"DESCRIBES",relatedSpdxElement:"SPDXRef-Image"},
    {spdxElementId:"SPDXRef-Image",relationshipType:"CONTAINS",relatedSpdxElement:"SPDXRef-Executable"}] +
    [$packages[] | {spdxElementId:"SPDXRef-Image",relationshipType:"CONTAINS",relatedSpdxElement:.SPDXID}])
}
