#import "Artwork.h"

const std::vector<const Artwork*>& all_artworks() {
  static const std::vector<const Artwork*> artworks = {
      &views_thumb_artwork(), &views_finger_artwork(), &photo_artwork(),
      &stylized_artwork()};
  return artworks;
}

const Artwork& artwork_named(NSString* identifier) {
  for (const Artwork* artwork : all_artworks())
    if ([artwork->identifier isEqualToString:identifier]) return *artwork;
  return *all_artworks().front();
}
