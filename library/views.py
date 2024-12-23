from django.shortcuts import render
from .models import GameLog, Distributor
from django.views import generic
# from gamelibrary_manager.settings import IGDBsession


def index(request):
    """View function for home library page."""

    # Generate counts of some of the main objects
    num_gamelogs = GameLog.objects.count()
    num_dists = Distributor.objects.count()

    num_steamgames = GameLog.objects.filter(distributor__exact=1).count()

    context = {
        'num_gamelogs': num_gamelogs,
        'num_dists': num_dists,
        'num_steamgames': num_steamgames,
    }

    # Render the HTML template index.html with the data in the context variable
    return render(request, 'index.html', context=context)

class GameListView(generic.ListView):
    model = GameLog
    context_object_name = 'game_list'   # name for the list as a template variable
    template_name = 'games/list.html'
    paginate_by = 10
    
    def get_context_data(self, **kwargs):
        context = super(GameListView, self).get_context_data(**kwargs)

        # Add data to context
        context['addit_data'] = 'Additional context var'
        return context
    
class GameDetailView(generic.DetailView):
    model = GameLog


# async def json_api_request(query: str, endpoint: str = ''):
#     """Make an IGDB API request/query to the specified endpoint
#     and return the decoded response as json.

#     Request to /games endpoint by default if no endpoint arg given"""
#     async with IGDBsession.request("POST", endpoint, data=query) as response:
#         return await response.json()

# async def partial_search(request):
#     if request.htmx:
#         search = request.GET.get('q')
#         page_num = int(request.GET.get('page', 1))
#         more_loadable = False

#         if search:
#             q = f'f name, cover, first_release_date, genres, keywords, themes, total_rating, summary;\
#                   w name ~ *"{search}"*; sort total_rating desc;\
#                   limit 5; offset {(page_num-1)*4};'
#             results = await json_api_request('games', q)
#             if len(results) > 4:
#                 more_loadable = True
#                 results = results[:4]
                    
#             # Collect all reference fields' IDs for extra requests
#             ref_ids = {'cover':[], 'genres':[], 'keywords':[], 'themes':[]}
#             ids_dict = dict()
#             for field in ref_ids.keys():
#                 # List all IDs
#                 ref_ids[field] = [game[field] for game in results if field in game]
#                 try:
#                     if not isinstance(ref_ids[field][0], int):
#                     # Flatten lists into sets
#                         ref_ids[field] = {id for ids in ref_ids[field] for id in ids}
#                 except IndexError:
#                     pass
#                 if ref_ids[field]:
#                     if field in ('cover'): # IDs to replace with URL
#                         replace_value = 'url'
#                     else: # Replace with name
#                         replace_value = 'name'

#                     # Request all references
#                     ref_q = f'f {replace_value}; w id = ({",".join(str(id) for id in ref_ids[field])});'
#                     endpoint = field
#                     if field[-1] != 's':
#                         endpoint += 's'
#                     ids_dict[field] = { ref['id']: ref[replace_value]
#                         for ref in await json_api_request(endpoint, ref_q)
#                     }

#             for game in results:
#                 # Update cover referenced ID values to their URLs
#                 if 'cover' in game:
#                     game['cover'] = ids_dict['cover'].get(game['cover'], '')
#                 else:
#                     game['cover'] = ''
#                 # Update lists of referenced ID values to their names
#                 for field in ids_dict.keys():
#                     if field == 'cover': continue
#                     if field in game:
#                         for i in range( len(game[field])):
#                             ref_id = game[field][i]
#                             game[field][i] = ids_dict[field].get(ref_id, '')
#         else:
#             results = []

#         return render(
#             request=request,
#             template_name='partial_results.html',
#             context={
#                 'page': page_num+1,
#                 'results': results,
#                 'more_loadable': more_loadable
#             }
#         )
#     return render(request, 'partial_search.html')